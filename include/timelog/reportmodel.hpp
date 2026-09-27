// The report page: what would be sent for a period, and the sending of it.
//
// The rows are the days of the report, each with the lines the far end is given for it. Nothing
// here works anything out; the report comes from timelog-core and the request from timelog-net.

#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>

#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/report.hpp"
#include "timelog/submitter.hpp"

namespace timelog
{

class ReportModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the report.")

   // Zero is a day, one a week, two a month.
   Q_PROPERTY(int span READ span WRITE setSpan NOTIFY periodChanged)
   Q_PROPERTY(QStringList categories READ categories NOTIFY reportChanged)
   Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY reportChanged)
   Q_PROPERTY(QString periodText READ periodText NOTIFY reportChanged)
   Q_PROPERTY(int dayCount READ dayCount NOTIFY reportChanged)
   Q_PROPERTY(QString totalText READ totalText NOTIFY reportChanged)
   // Where the report goes, as the method and the address. Empty where the configuration names no
   // server for the category in view.
   Q_PROPERTY(QString address READ address NOTIFY reportChanged)
   // Whether the request will carry credentials and where they come from. Never the value.
   Q_PROPERTY(QString credentials READ credentials NOTIFY reportChanged)
   Q_PROPERTY(bool credentialsInTheFile READ credentialsInTheFile NOTIFY reportChanged)
   Q_PROPERTY(bool anythingToSend READ anythingToSend NOTIFY reportChanged)

   Q_PROPERTY(bool asking READ asking NOTIFY sendingChanged)
   Q_PROPERTY(bool sending READ sending NOTIFY sendingChanged)
   Q_PROPERTY(QString askText READ askText NOTIFY sendingChanged)
   Q_PROPERTY(QString outcome READ outcome NOTIFY sendingChanged)
   Q_PROPERTY(bool outcomeGood READ outcomeGood NOTIFY sendingChanged)

   public:
   enum Role
   {
      DateRole = Qt::UserRole + 1,
      // The day as it is read, such as "Fri 25 Sep".
      DayRole,
      // The lines of that day, exactly as the far end is given them.
      BodyRole,
      SpentRole
   };

   explicit ReportModel(QObject *parent = nullptr);

   // The configuration and the log, which change only when the files are read again.
   void setSource(const Config &config, std::vector<Entry> entries);
   // The day the period is taken around, which the rest of the window also turns on.
   void setDate(const std::string &date);

   int span() const
   {
      return theSpan;
   }
   void setSpan(int span);
   QStringList categories() const;
   QString category() const
   {
      return QString::fromStdString(theCategory);
   }
   void setCategory(const QString &category);
   QString periodText() const;
   int dayCount() const
   {
      return static_cast<int>(theReport.days.size());
   }
   QString totalText() const;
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

   // The day the period that many periods away is taken around, which is what steps the page.
   Q_INVOKABLE QString dateAfter(int by) const;
   // Asks before anything is sent. This is the one thing here that reaches outside the machine.
   Q_INVOKABLE void ask();
   Q_INVOKABLE void confirm();
   Q_INVOKABLE void cancel();

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   signals:
   void periodChanged();
   void reportChanged();
   void sendingChanged();

   private:
   void rebuild();
   // The first and the last day of the period the date in hand falls in.
   void bounds(std::string *first, std::string *last) const;

   Config theConfig;
   std::vector<Entry> theEntries;
   std::string theDate;
   std::string theCategory;
   int theSpan = 1;

   Report theReport;
   bool theAsking = false;
   QString theOutcome;
   bool theOutcomeGood = false;
   Submitter theSubmitter;
};

}  // namespace timelog
