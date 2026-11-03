#include "timelog/mirror.hpp"

#include <QCryptographicHash>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <QUrlQuery>

#include <memory>

namespace timelog
{

namespace
{

// A request that has failed is tried again after this long.
constexpr int retryMilliseconds = 5000;
// An events request is held by the server for up to 25 seconds, so it may take a little longer.
constexpr int listenMilliseconds = 40000;
constexpr int waitMilliseconds = 10000;
// How often the port of the tunnel is tried while ssh logs in, and how long one try may take. A
// port nothing listens on can take a second or more to refuse a connection on Windows, so a try is
// given up on rather than waited out.
constexpr int knockMilliseconds = 50;
constexpr int tryMilliseconds = 100;

QString versionOf(const QByteArray &data)
{
   return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

}  // namespace

Mirror::Mirror(const QString &destination, QObject *parent)
    : QObject(parent)
    , theDestination(destination.trimmed())
    , theToken(qgetenv("TIMELOG_TOKEN"))
{
}

Mirror::~Mirror()
{
   theTunnel.kill();
   theTunnel.waitForFinished();
}

void Mirror::tunnel(std::function<void(const QString &)> then)
{
   // The tunnel is open where ssh runs and nothing is still waiting for it to log in.
   if (theTunnel.state() != QProcess::NotRunning && theOpening.empty())
   {
      then(QString());
      return;
   }
   theOpening.push_back(std::move(then));
   if (theOpening.size() > 1) return;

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
   theKnocking.start();
   knock();
}

void Mirror::knock()
{
   // The port is opened once ssh has logged in, so the tunnel is up when it takes a connection.
   // An ssh that has stopped will never open it.
   const bool stopped = theTunnel.state() == QProcess::NotRunning;
   if (stopped || theKnocking.hasExpired(waitMilliseconds))
   {
      if (stopped && theTunnel.error() == QProcess::FailedToStart)
      {
         opened("cannot run ssh: " + theTunnel.errorString());
         return;
      }
      const QString said = QString::fromLocal8Bit(theTunnel.readAllStandardError()).trimmed();
      theTunnel.kill();
      theTunnel.waitForFinished();
      opened("cannot reach " + theDestination + " over ssh" + (said.isEmpty() ? QString() : ": " + said));
      return;
   }

   auto *probe = new QTcpSocket(this);
   const auto settled = std::make_shared<bool>(false);
   const auto again = [this, probe, settled]
   {
      if (*settled) return;
      *settled = true;
      probe->abort();
      probe->deleteLater();
      QTimer::singleShot(knockMilliseconds, this, &Mirror::knock);
   };
   connect(probe, &QTcpSocket::connected, this, [this, probe, settled]
           {
      if (*settled) return;
      *settled = true;
      probe->deleteLater();
      opened(QString()); });
   connect(probe, &QTcpSocket::errorOccurred, this, again);
   QTimer::singleShot(tryMilliseconds, this, again);
   probe->connectToHost(QHostAddress::LocalHost, theLocalPort);
}

void Mirror::opened(const QString &trouble)
{
   const auto waiting = std::move(theOpening);
   theOpening.clear();
   for (const auto &then : waiting) then(trouble);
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

std::optional<std::string> Mirror::read(const std::string &name) const
{
   const auto found = theFiles.constFind(QString::fromStdString(name));
   if (found == theFiles.constEnd()) return std::nullopt;
   return found->toStdString();
}

bool Mirror::write(const std::string &name, const std::string &text)
{
   if (!theLoaded) return false;
   const QString key = QString::fromStdString(name);
   theFiles[key] = QByteArray::fromStdString(text);
   push(key);
   return true;
}

QString Mirror::heldVersion(const QString &name) const
{
   return versionOf(theFiles.value(name));
}

void Mirror::keep(const QString &name, const QByteArray &data, const QString &version)
{
   theVersions[name] = version;
   theFiles[name] = data;
}

void Mirror::start()
{
   listen();
}

void Mirror::push(const QString &name)
{
   const QByteArray data = theFiles.value(name);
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
   tunnel([this](const QString &closed)
          {
      if (!closed.isEmpty())
      {
         setOnline(false);
         emit trouble(closed);
         QTimer::singleShot(retryMilliseconds, this, &Mirror::listen);
         return;
      }

      // The first request knows no versions, so the server answers it at once with every file it
      // holds. Each one after it is held until something changes.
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
            if (at.value().toString() != known && heldVersion(at.key()) == known) fetch(at.key());
         }
         if (!theLoaded && theFetching.isEmpty())
         {
            theLoaded = true;
            emit changed();
         }
         listen(); });
   });
}

void Mirror::setOnline(bool online)
{
   if (online == theOnline) return;
   theOnline = online;
   emit onlineChanged();
}

void Mirror::fetch(const QString &name)
{
   theFetching.insert(name);
   QNetworkReply *reply = theNetwork.get(request("/files/" + name));
   connect(reply, &QNetworkReply::finished, this, [this, reply, name]
           {
      reply->deleteLater();
      const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
      if (reply->error() != QNetworkReply::NoError && status != 404)
      {
         emit trouble("cannot fetch " + name + ": " + reply->errorString());
         QTimer::singleShot(retryMilliseconds, this, [this, name] { fetch(name); });
         return;
      }
      // A file taken off the server since it was listed is left out.
      if (status != 404) keep(name, reply->readAll(), QString::fromLatin1(reply->rawHeader("ETag")));
      theFetching.remove(name);
      if (!theFetching.isEmpty()) return;
      theLoaded = true;
      emit changed(); });
}

}  // namespace timelog
