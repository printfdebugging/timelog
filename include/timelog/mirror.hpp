// The files a timelog server holds, kept in memory in this window and in step with the server both
// ways. Nothing of them is written to this machine.
//
// The server is reached through an ssh tunnel to the machine it runs on, so ssh decides who may
// reach it and carries everything encrypted. Nothing here waits on it: the tunnel is opened and the
// files are fetched while the window goes on, and changed says when they have come.
//
// A file written here is sent to the server along with the version it was changed from, and the
// server refuses it where another machine changed the file in between. A file changed on the
// server, by another machine or by hand, is fetched as soon as the server says so. The protocol is
// described at the top of timelog-server.py, in the repository of the server.

#pragma once

#include <QElapsedTimer>
#include <QMap>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QProcess>
#include <QSet>
#include <QString>

#include <functional>
#include <vector>

#include "timelog/files.hpp"

class QNetworkReply;

namespace timelog
{

class Mirror : public QObject, public Files
{
   Q_OBJECT

   public:
   // The port the server listens on, on the machine it runs on. It is PORT in timelog-server.py, in
   // the repository of the server, so the two are changed together.
   static constexpr int thePort = 8765;

   // The machine the server runs on, written as ssh takes it: me@192.168.1.50, or a name from
   // ~/.ssh/config.
   explicit Mirror(const QString &destination, QObject *parent = nullptr);
   ~Mirror() override;

   // Opens the tunnel, fetches every file the server holds and from then on fetches every file it
   // changes. It returns at once, and changed is emitted once the files have come.
   void start();

   // Whether the files the server held when it was first reached have all come.
   bool loaded() const
   {
      return theLoaded;
   }

   // Whether the last request to the server was answered.
   bool online() const
   {
      return theOnline;
   }

   std::optional<std::string> read(const std::string &name) const override;
   // Holds the text as the file and sends it to the server. Nothing is written before the files
   // have come, as it would be written over a file the window has not yet seen.
   bool write(const std::string &name, const std::string &text) override;
   std::string where() const override
   {
      return theDestination.toStdString();
   }

   signals:
   // The files have come, or one of them was fetched again from the server.
   void changed();
   // Something went wrong in keeping the two in step, said in a line.
   void trouble(const QString &what);
   void onlineChanged();

   private:
   // Opens the tunnel where it is not open, and then answers with nothing where it carries a
   // connection and with what went wrong where it does not.
   void tunnel(std::function<void(const QString &)> then);
   // Tries the port the tunnel is to open, again and again until ssh has logged in.
   void knock();
   void opened(const QString &trouble);
   QNetworkRequest request(const QString &path) const;
   void push(const QString &name);
   void listen();
   void fetch(const QString &name);
   // Holds what the server sent for a file and takes its version as the one the copy is at.
   void keep(const QString &name, const QByteArray &data, const QString &version);
   QString heldVersion(const QString &name) const;
   void setOnline(bool online);

   QString theDestination;
   QProcess theTunnel;
   // The port on this machine that the tunnel carries to the server.
   quint16 theLocalPort = 0;
   // How long ssh has been logging in, and what is waiting for it to be done.
   QElapsedTimer theKnocking;
   std::vector<std::function<void(const QString &)>> theOpening;
   QByteArray theToken;
   QNetworkAccessManager theNetwork;
   // The files, and for each the version of the server it was last in step with.
   QMap<QString, QByteArray> theFiles;
   QMap<QString, QString> theVersions;
   // The digest of the versions the server last reported, which an events request hands back.
   QByteArray theKnown;
   // The files on their way to the server, and those written again while they were.
   QSet<QString> theSending;
   QSet<QString> theWaiting;
   // The files on their way from the server.
   QSet<QString> theFetching;
   bool theLoaded = false;
   bool theOnline = false;
};

}  // namespace timelog
