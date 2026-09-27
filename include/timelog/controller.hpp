// What the interface talks to. It holds the directory, reads it, and hands the views the rows they
// draw. No arithmetic of its own lives here.

#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>

#include <memory>

#include "timelog/reportmodel.hpp"
#include "timelog/sheetmodel.hpp"
#include "timelog/submission.hpp"
#include "timelog/store.hpp"

namespace timelog
{

class Controller : public QObject
{
   Q_OBJECT
   QML_ELEMENT

   Q_PROPERTY(QString directory READ directory NOTIFY changed)
   Q_PROPERTY(QString date READ date WRITE setDate NOTIFY changed)
   Q_PROPERTY(QString today READ today NOTIFY changed)
   Q_PROPERTY(QString error READ error NOTIFY changed)
   Q_PROPERTY(QStringList chains READ chains NOTIFY changed)
   Q_PROPERTY(timelog::SheetModel *sheet READ sheet CONSTANT)
   Q_PROPERTY(timelog::Submission *submission READ submission CONSTANT)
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
   QString error() const;
   QStringList chains() const
   {
      return theChains;
   }

   SheetModel *sheet() const
   {
      return theSheet.get();
   }
   Submission *submission() const
   {
      return theSubmission.get();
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

   // Changes the words of the entry on that line, keeping the tag it was filed under. An entry
   // that ran through midnight is two rows of one line, so either of them reaches the same line.
   Q_INVOKABLE bool editDescription(int line, const QString &description);

   // The gap between the last stamp of the log and now, as hours and minutes. It is what an
   // entry saved this moment would be worth.
   Q_INVOKABLE QString sinceText() const;

   // Shows the day that many days from the one on screen.
   Q_INVOKABLE void stepDay(int by);
   Q_INVOKABLE void goToday();

   // The chains that hold what was typed, wherever they hold it, longest-matching first. The one
   // list, matched the one way, for the entry field and the panel alike.
   Q_INVOKABLE QStringList matchingChains(const QString &typed) const;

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
   QStringList theChains;

   std::unique_ptr<SheetModel> theSheet;
   std::unique_ptr<Submission> theSubmission;
   std::unique_ptr<ReportModel> theReport;
};

}  // namespace timelog
