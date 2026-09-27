// Putting a report on the wire.
//
// This is the one thing in the application that reaches outside the machine, so it is kept apart
// from everything else: it takes a target and the fields of a report, sends them, and says what
// came back. What the report holds and how the form is built is worked out in timelog-core with
// no Qt in it at all.

#pragma once

#include <QObject>
#include <QString>

#include <vector>

#include "timelog/config.hpp"
#include "timelog/report.hpp"

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

namespace timelog
{

class Submitter : public QObject
{
   Q_OBJECT

   public:
   // How long the far end has to answer at all, and how long the whole request may take. Both
   // match what the editor plugins allow.
   static constexpr int theConnectSeconds = 4;
   static constexpr int theWholeSeconds = 60;

   explicit Submitter(QObject *parent = nullptr);
   ~Submitter() override;

   // Sends the fields to the target as one form. The address, the method and the header are each
   // read through the environment, so a value naming a variable stands for what that holds.
   // Nothing happens while a request is already running.
   void send(const ServerTarget &target, const std::vector<ReportField> &fields);

   bool running() const
   {
      return theReply != nullptr;
   }
   void cancel();

   signals:
   // Sent is true only where the far end answered with a status that says so. Status is what it
   // answered with, and zero where the request never got that far.
   void done(bool sent, int status, const QString &message);

   private:
   void finish(bool sent, int status, const QString &message);

   QNetworkAccessManager *theNetwork = nullptr;
   QNetworkReply *theReply = nullptr;
   QTimer *theConnect = nullptr;
   QTimer *theWhole = nullptr;
};

}  // namespace timelog
