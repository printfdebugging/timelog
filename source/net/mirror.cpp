#include "timelog/mirror.hpp"

#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrlQuery>

namespace timelog
{

namespace
{

// A request that has failed is tried again after this long.
constexpr int retryMilliseconds = 5000;
// An events request is held by the server for up to 25 seconds, so it may take a little longer.
constexpr int listenMilliseconds = 40000;
constexpr int waitMilliseconds = 10000;

QString versionOf(const QByteArray &data)
{
   return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

// Waits for a reply, and gives up on it after the time given.
void await(QNetworkReply *reply, int milliseconds)
{
   QEventLoop loop;
   QTimer::singleShot(milliseconds, &loop, [reply] { reply->abort(); });
   QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
   if (!reply->isFinished()) loop.exec();
}

}  // namespace

Mirror::Mirror(const QString &destination, QObject *parent)
    : QObject(parent)
    , theDestination(destination.trimmed())
    , theToken(qgetenv("TIMELOG_TOKEN"))
{
   QString place = theDestination;
   place.replace(QRegularExpression("[^A-Za-z0-9._-]"), "-");
   theDirectory = QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)).filePath("server-" + place);
   QDir().mkpath(theDirectory);
}

Mirror::~Mirror()
{
   theTunnel.kill();
   theTunnel.waitForFinished();
}

QString Mirror::tunnel()
{
   if (theTunnel.state() != QProcess::NotRunning) return QString();

   // A port that is free now, which ssh takes a moment later.
   QTcpServer free;
   free.listen(QHostAddress::LocalHost);
   theLocalPort = free.serverPort();
   free.close();

   // There is no terminal to answer a question on, so ssh asks none. A machine it has never
   // reached is remembered on the first connection, as answering yes would.
   const QStringList options = {
      "-N",
      "-o", "BatchMode=yes",
      "-o", "StrictHostKeyChecking=accept-new",
      "-o", "ExitOnForwardFailure=yes",
      "-o", "ConnectTimeout=5",
      "-o", "ServerAliveInterval=15",
      "-L", QString("127.0.0.1:%1:127.0.0.1:%2").arg(theLocalPort).arg(thePort),
      theDestination,
   };
   theTunnel.start("ssh", options);
   if (!theTunnel.waitForStarted(waitMilliseconds)) return "cannot run ssh: " + theTunnel.errorString();

   // The port is opened once ssh has logged in, so the tunnel is up when it takes a connection.
   QElapsedTimer waited;
   waited.start();
   while (!waited.hasExpired(waitMilliseconds) && !theTunnel.waitForFinished(100))
   {
      QTcpSocket probe;
      probe.connectToHost(QHostAddress::LocalHost, theLocalPort);
      if (probe.waitForConnected(100)) return QString();
   }

   const QString said = QString::fromLocal8Bit(theTunnel.readAllStandardError()).trimmed();
   theTunnel.kill();
   theTunnel.waitForFinished();
   return "cannot reach " + theDestination + " over ssh" + (said.isEmpty() ? QString() : ": " + said);
}

QString Mirror::pathOf(const QString &name) const
{
   return QDir(theDirectory).filePath(name);
}

QString Mirror::localVersion(const QString &name) const
{
   QFile file(pathOf(name));
   if (!file.open(QIODevice::ReadOnly)) return versionOf(QByteArray());
   return versionOf(file.readAll());
}

QNetworkRequest Mirror::request(const QString &path) const
{
   QUrl address;
   address.setScheme("http");
   address.setHost("127.0.0.1");
   address.setPort(theLocalPort);
   address.setPath(path);
   QNetworkRequest held(address);
   if (!theToken.isEmpty()) held.setRawHeader("Authorization", "Bearer " + theToken);
   return held;
}

QString Mirror::pull()
{
   const QString closed = tunnel();
   setOnline(closed.isEmpty());
   if (!closed.isEmpty()) return closed;

   std::unique_ptr<QNetworkReply> listing(theNetwork.get(request("/files")));
   await(listing.get(), waitMilliseconds);
   setOnline(listing->error() == QNetworkReply::NoError);
   if (listing->error() != QNetworkReply::NoError) return "cannot reach the server: " + listing->errorString();
   theKnown = listing->rawHeader("X-Versions");

   const QJsonObject versions = QJsonDocument::fromJson(listing->readAll()).object();
   for (auto at = versions.begin(); at != versions.end(); ++at)
   {
      if (theVersions.value(at.key()) == at.value().toString() && localVersion(at.key()) == at.value().toString()) continue;
      std::unique_ptr<QNetworkReply> file(theNetwork.get(request("/files/" + at.key())));
      await(file.get(), waitMilliseconds);
      if (file->error() != QNetworkReply::NoError) return "cannot fetch " + at.key() + ": " + file->errorString();
      keep(at.key(), file->readAll(), QString::fromLatin1(file->rawHeader("ETag")));
   }
   return QString();
}

void Mirror::keep(const QString &name, const QByteArray &data, const QString &version)
{
   // The version is taken before the file is written, so the write seen by the watcher matches it
   // and is not sent back.
   theVersions[name] = version;
   QFile file(pathOf(name));
   if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
   {
      emit trouble("cannot write " + pathOf(name));
      return;
   }
   file.write(data);
}

void Mirror::start()
{
   connect(&theWatcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path)
           {
      watch();
      push(QFileInfo(path).fileName()); });
   connect(&theWatcher, &QFileSystemWatcher::directoryChanged, this, [this] { watch(); });
   theWatcher.addPath(theDirectory);
   watch();
   listen();
}

// A file that was replaced rather than written over drops out of the watcher, and a new file
// was never in it, so every file is offered to it again.
void Mirror::watch()
{
   const QStringList names = QDir(theDirectory).entryList(QDir::Files);
   for (const auto &name : names)
   {
      if (theWatcher.files().contains(pathOf(name))) continue;
      theWatcher.addPath(pathOf(name));
      push(name);
   }
}

void Mirror::push(const QString &name)
{
   QFile file(pathOf(name));
   if (!file.open(QIODevice::ReadOnly)) return;
   const QByteArray data = file.readAll();
   const QString version = versionOf(data);
   const QString from = theVersions.value(name, versionOf(QByteArray()));
   if (version == from) return;
   if (theSending.contains(name))
   {
      theWaiting.insert(name);
      return;
   }
   theSending.insert(name);

   QNetworkRequest held = request("/files/" + name);
   held.setRawHeader("If-Match", from.toLatin1());
   held.setHeader(QNetworkRequest::ContentTypeHeader, "text/plain; charset=utf-8");
   QNetworkReply *reply = theNetwork.put(held, data);
   connect(reply, &QNetworkReply::finished, this, [this, reply, name]
           {
      reply->deleteLater();
      theSending.remove(name);
      const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
      setOnline(status != 0);
      if (status == 200)
         theVersions[name] = QString::fromLatin1(reply->rawHeader("ETag"));
      else if (status == 412)
      {
         // Another machine changed the file since this copy last had it, so its version is kept
         // and the change made here goes.
         keep(name, reply->readAll(), QString::fromLatin1(reply->rawHeader("ETag")));
         emit trouble(name + " was changed on another machine, so the change made here was not kept");
         emit changed();
      }
      else
      {
         emit trouble("cannot send " + name + " to the server: " + reply->errorString());
         QTimer::singleShot(retryMilliseconds, this, [this, name] { push(name); });
         return;
      }
      if (theWaiting.remove(name)) push(name); });
}

void Mirror::listen()
{
   const QString closed = tunnel();
   if (!closed.isEmpty())
   {
      setOnline(false);
      emit trouble(closed);
      QTimer::singleShot(retryMilliseconds, this, &Mirror::listen);
      return;
   }

   QNetworkRequest held = request("/events");
   QUrl address = held.url();
   address.setQuery(QUrlQuery { { "known", QString::fromLatin1(theKnown) } });
   held.setUrl(address);
   held.setTransferTimeout(listenMilliseconds);
   QNetworkReply *reply = theNetwork.get(held);
   connect(reply, &QNetworkReply::finished, this, [this, reply]
           {
      reply->deleteLater();
      setOnline(reply->error() == QNetworkReply::NoError);
      if (reply->error() != QNetworkReply::NoError)
      {
         emit trouble("cannot reach the server: " + reply->errorString());
         QTimer::singleShot(retryMilliseconds, this, &Mirror::listen);
         return;
      }
      theKnown = reply->rawHeader("X-Versions");

      // A file that also holds a change made here and not yet sent is left alone, and the
      // server refuses that change when it arrives.
      const QJsonObject versions = QJsonDocument::fromJson(reply->readAll()).object();
      for (auto at = versions.begin(); at != versions.end(); ++at)
      {
         const QString known = theVersions.value(at.key(), versionOf(QByteArray()));
         if (at.value().toString() != known && localVersion(at.key()) == known) fetch(at.key());
      }
      listen(); });
}

void Mirror::setOnline(bool online)
{
   if (online == theOnline) return;
   theOnline = online;
   emit onlineChanged();
}

void Mirror::fetch(const QString &name)
{
   QNetworkReply *reply = theNetwork.get(request("/files/" + name));
   connect(reply, &QNetworkReply::finished, this, [this, reply, name]
           {
      reply->deleteLater();
      if (reply->error() != QNetworkReply::NoError)
      {
         emit trouble("cannot fetch " + name + ": " + reply->errorString());
         return;
      }
      keep(name, reply->readAll(), QString::fromLatin1(reply->rawHeader("ETag")));
      emit changed(); });
}

}  // namespace timelog
