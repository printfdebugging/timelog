// What the interface talks to. It holds the directory, reads it, and hands the views the rows they
// draw. No arithmetic of its own lives here.

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <QtQmlIntegration>

#include <memory>

#include "timelog/aheadmodel.hpp"
#include "timelog/chartmodel.hpp"
#include "timelog/reportmodel.hpp"
#include "timelog/breakdownmodel.hpp"
#include "timelog/store.hpp"
#include "timelog/timelinemodel.hpp"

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
   Q_PROPERTY(QStringList chains READ chains NOTIFY changed)
   Q_PROPERTY(timelog::TimelineModel *timeline READ timeline CONSTANT)
   Q_PROPERTY(timelog::AheadModel *ahead READ aheadRows CONSTANT)
   Q_PROPERTY(timelog::BreakdownModel *where READ where CONSTANT)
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
   BreakdownModel *where() const
   {
      return theWhere.get();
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

   // The chains that hold what was typed, wherever they hold it, longest-matching first. The one
   // list, matched the one way, for the entry field and the panel alike.
   Q_INVOKABLE QStringList matchingChains(const QString &typed) const;

   // What completing at that point of a line of the task list offers, as what a choice replaces
   // and the choices themselves. The chains come from the configuration held in the panel where
   // that parses and from the one on disk where it does not, so a half-edited configuration does
   // not stop the plan completing.
   Q_INVOKABLE QVariantMap taskCompletion(const QString &line, int at, const QString &config) const;

   // A file of the log directory as it stands, and putting it back. Saving answers with an empty
   // string where it took and with what was wrong where it did not.
   Q_INVOKABLE QString fileText(const QString &name) const;
   Q_INVOKABLE QString saveFile(const QString &name, const QString &text);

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
   QStringList theChains;

   std::unique_ptr<TimelineModel> theTimeline;
   std::unique_ptr<AheadModel> theAhead;
   std::unique_ptr<BreakdownModel> theWhere;
   std::unique_ptr<ChartModel> theChart;
   std::unique_ptr<ReportModel> theReport;
};

}  // namespace timelog
