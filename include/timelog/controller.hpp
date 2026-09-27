// What the interface talks to. It holds the directory, reads it, and hands the views the rows they
// draw. No arithmetic of its own lives here.

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>

#include <memory>

#include "timelog/aheadmodel.hpp"
#include "timelog/chartmodel.hpp"
#include "timelog/reportmodel.hpp"
#include "timelog/monthmodel.hpp"
#include "timelog/store.hpp"
#include "timelog/timelinemodel.hpp"
#include "timelog/yearmodel.hpp"

namespace timelog
{

class Controller : public QObject
{
   Q_OBJECT
   QML_ELEMENT

   Q_PROPERTY(QString directory READ directory NOTIFY changed)
   Q_PROPERTY(QString date READ date WRITE setDate NOTIFY changed)
   Q_PROPERTY(QString today READ today NOTIFY changed)
   Q_PROPERTY(bool showingToday READ showingToday NOTIFY changed)
   Q_PROPERTY(QString error READ error NOTIFY changed)
   Q_PROPERTY(QString loggedText READ loggedText NOTIFY changed)
   Q_PROPERTY(QString owedText READ owedText NOTIFY changed)
   Q_PROPERTY(QString monthName READ monthName NOTIFY changed)
   Q_PROPERTY(int year READ year NOTIFY changed)
   Q_PROPERTY(QStringList chains READ chains NOTIFY changed)
   Q_PROPERTY(timelog::TimelineModel *timeline READ timeline CONSTANT)
   Q_PROPERTY(timelog::AheadModel *ahead READ aheadRows CONSTANT)
   Q_PROPERTY(timelog::MonthModel *month READ month CONSTANT)
   Q_PROPERTY(timelog::MonthTotalsModel *monthTotals READ monthTotals CONSTANT)
   Q_PROPERTY(timelog::YearModel *yearGrid READ yearRows CONSTANT)
   Q_PROPERTY(timelog::ChartModel *chart READ chart CONSTANT)
   Q_PROPERTY(timelog::ReportModel *report READ report CONSTANT)

   public:
   explicit Controller(QObject *parent = nullptr);

   QString directory() const;
   QString date() const
   {
      return theDate;
   }
   void setDate(const QString &date);
   QString today() const;
   bool showingToday() const;
   QString error() const;
   QString loggedText() const
   {
      return theLoggedText;
   }
   QString owedText() const
   {
      return theOwedText;
   }
   QString monthName() const
   {
      return theMonthName;
   }
   int year() const
   {
      return theYearNumber;
   }
   QStringList chains() const
   {
      return theChains;
   }

   TimelineModel *timeline() const
   {
      return theTimeline.get();
   }
   AheadModel *aheadRows() const
   {
      return theAhead.get();
   }
   MonthModel *month() const
   {
      return theMonth.get();
   }
   MonthTotalsModel *monthTotals() const
   {
      return theMonthTotals.get();
   }
   YearModel *yearRows() const
   {
      return theYearModel.get();
   }
   ChartModel *chart() const
   {
      return theChart.get();
   }
   ReportModel *report() const
   {
      return theReport.get();
   }

   // Reads the three files again and fills the models.
   Q_INVOKABLE void reload();

   // Writes an entry with the time now, which closes whatever was being done since the line above
   // it in the log.
   Q_INVOKABLE bool addEntry(const QString &text);
   Q_INVOKABLE bool editEntry(int line, const QString &text);
   Q_INVOKABLE bool removeEntry(int line);

   // Shows the day that many days from the one on screen.
   Q_INVOKABLE void stepDay(int by);
   Q_INVOKABLE void goToday();

   // The prefixes a box asks for, so a box line can offer its own first word to start an entry
   // with.
   Q_INVOKABLE QString startOf(int boxIndex) const;

   // What would be sent for the category over the month on screen.
   Q_INVOKABLE QString reportFor(const QString &category) const;

   // Puts text on the clipboard, which QML has no way of its own to reach.
   Q_INVOKABLE void copy(const QString &text) const;

   // Every category the configuration names a server for.
   Q_INVOKABLE QStringList reportCategories() const;

   signals:
   void changed();

   private:
   // Reread says whether the log itself changed, since only then is the chart gathered again.
   void refill(bool reread);

   Store theStore;
   QString theDate;
   QString theLoggedText;
   QString theOwedText;
   QString theMonthName;
   int theYearNumber = 0;
   QStringList theChains;

   std::unique_ptr<TimelineModel> theTimeline;
   std::unique_ptr<AheadModel> theAhead;
   std::unique_ptr<MonthModel> theMonth;
   std::unique_ptr<MonthTotalsModel> theMonthTotals;
   std::unique_ptr<YearModel> theYearModel;
   std::unique_ptr<ChartModel> theChart;
   std::unique_ptr<ReportModel> theReport;
};

}  // namespace timelog
