// A copy on this machine of the directory a timelog server holds, kept in step with it both ways.
// The server is reached through an ssh tunnel to the machine it runs on, so ssh decides who may
// reach it and carries everything encrypted.
//
// The window reads and writes the copy as it would a directory chosen on this machine. A file written
// here is sent to the server along with the version it was changed from, and the server refuses it
// where another machine changed the file in between. A file changed on the server, by another
// machine or by hand, is fetched as soon as the server says so. The protocol is described at the
// top of server/timelog-server.py.

#pragma once

#include <QFileSystemWatcher>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QString>

class QNetworkReply;

namespace timelog
{

class Mirror : public QObject
{
   Q_OBJECT

   public:
   // The port the server listens on, on the machine it runs on. It is PORT in
   // server/timelog-server.py, so the two are changed together.
   static constexpr int thePort = 8765;

   // The machine the server runs on, written as ssh takes it: me@192.168.1.50, or a name from
   // ~/.ssh/config.
   explicit Mirror(const QString &destination, QObject *parent = nullptr);
   ~Mirror() override;

   // The directory the copy is kept in, under the cache directory of the user and named for the
   // server.
   const QString &directory() const
   {
      return theDirectory;
   }

   // Fetches every file the server holds into the directory and waits for them. The answer is
   // empty where it worked and says what went wrong where it did not.
   QString pull();

   // Sends every file written here from now on, and fetches every file the server changes.
   void start();

   // Whether the last request to the server was answered.
   bool online() const
   {
      return theOnline;
   }

   signals:
   // A file was fetched from the server, so the directory holds something new.
   void changed();
   // Something went wrong in keeping the two in step, said in a line.
   void trouble(const QString &what);
   void onlineChanged();

   private:
   // Opens the tunnel where it is not open. The answer is empty where it carries a connection and
   // says what went wrong where it does not.
   QString tunnel();
   QNetworkRequest request(const QString &path) const;
   void push(const QString &name);
   void listen();
   void fetch(const QString &name);
   // Writes what the server sent for a file and takes its version as the one the copy is at.
   void keep(const QString &name, const QByteArray &data, const QString &version);
   QString pathOf(const QString &name) const;
   QString localVersion(const QString &name) const;
   void watch();
   void setOnline(bool online);

   QString theDestination;
   QProcess theTunnel;
   // The port on this machine that the tunnel carries to the server.
   quint16 theLocalPort = 0;
   QString theDirectory;
   QByteArray theToken;
   QNetworkAccessManager theNetwork;
   QFileSystemWatcher theWatcher;
   // For each file, the version of the server the copy was last in step with.
   QMap<QString, QString> theVersions;
   // The digest of the versions the server last reported, which an events request hands back.
   QByteArray theKnown;
   // The files on their way to the server, and those written again while they were.
   QSet<QString> theSending;
   QSet<QString> theWaiting;
   bool theOnline = false;
};

}  // namespace timelog
