// The report for a stretch of days, and the sending of it.
//
// It holds one period at a time: the text that would go on the wire, the question asked before
// anything leaves the machine, and what came back. Nothing is worked out here; the report comes
// from timelog-core and the request from timelog-net.

#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration>

#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/report.hpp"
#include "timelog/submitter.hpp"

namespace timelog
{

class Submission : public QObject
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the submission.")

   // True while the panel holding it stands.
   Q_PROPERTY(bool open READ open NOTIFY changed)
   Q_PROPERTY(QString category READ category NOTIFY changed)
   // The days the report covers, as they are read rather than as they are written.
   Q_PROPERTY(QString periodText READ periodText NOTIFY changed)
   // The report itself, which is what would be sent and what is copied.
   Q_PROPERTY(QString text READ text NOTIFY changed)
   // Where the report goes, as the method and the address.
   Q_PROPERTY(QString address READ address NOTIFY changed)
   // Whether the request will carry credentials and where they come from. Never the value.
   Q_PROPERTY(QString credentials READ credentials NOTIFY changed)
   Q_PROPERTY(bool credentialsInTheFile READ credentialsInTheFile NOTIFY changed)
   Q_PROPERTY(bool anythingToSend READ anythingToSend NOTIFY changed)

   Q_PROPERTY(bool asking READ asking NOTIFY changed)
   Q_PROPERTY(bool sending READ sending NOTIFY changed)
   Q_PROPERTY(QString askText READ askText NOTIFY changed)
   Q_PROPERTY(QString outcome READ outcome NOTIFY changed)
   Q_PROPERTY(bool outcomeGood READ outcomeGood NOTIFY changed)

   public:
   explicit Submission(QObject *parent = nullptr);

   // The configuration and the log, which change only when the files are read again.
   void setSource(const Config &config, std::vector<Entry> entries);

   bool open() const
   {
      return theOpen;
   }
   QString category() const
   {
      return QString::fromStdString(theReport.category);
   }
   QString periodText() const;
   QString text() const;
   QString address() const;
   QString credentials() const;
   bool credentialsInTheFile() const;
   bool anythingToSend() const;

   bool asking() const
   {
      return theAsking;
   }
   bool sending() const
   {
      return theSubmitter.running();
   }
   QString askText() const;
   QString outcome() const
   {
      return theOutcome;
   }
   bool outcomeGood() const
   {
      return theOutcomeGood;
   }

   // Builds the report for those days and opens on it. It answers false where the configuration
   // marks no server, since then there is nothing the window could do with what it built.
   Q_INVOKABLE bool begin(const QString &first, const QString &last);
   Q_INVOKABLE void close();

   // Asks before anything is sent. This is the one thing here that reaches outside the machine.
   Q_INVOKABLE void ask();
   Q_INVOKABLE void confirm();
   Q_INVOKABLE void cancel();

   signals:
   void changed();

   private:
   void rebuild();

   Config theConfig;
   std::vector<Entry> theEntries;
   std::string theFirst;
   std::string theLast;

   Report theReport;
   bool theOpen = false;
   bool theAsking = false;
   QString theOutcome;
   bool theOutcomeGood = false;
   Submitter theSubmitter;
};

}  // namespace timelog
