// The timesheet as a flat list of rows: a week, then the days of an open week, then the entries
// of each of those days.
//
// The rows are flat rather than nested so that one cursor walks the page and one list draws it.
// A week that is closed contributes one row and nothing under it. Nothing here works anything
// out; the weeks come from timelog-core.

#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration>

#include <set>
#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/sheet.hpp"

namespace timelog
{

class SheetModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the timesheet.")

   Q_PROPERTY(int count READ rowCount NOTIFY changed)
   // Each configured category over the weeks of this year, a week at a time. "weeks" holds one
   // map a week, oldest first, with "month" naming the month on the first week of each. "rows"
   // holds one map a category, with its "name", a "cells" list that runs alongside "weeks", the
   // hours of the whole year as "total" with a "totalTip", and how many "parts" it has, which are
   // the last pieces of the tags its entries were filed under. A cell holds its hours as "text",
   // empty on a week still to come, what it came to against the longest week of its row as
   // "share", from nought to one, and a "tip".
   Q_PROPERTY(QVariantMap tagsByWeek READ tagsByWeek NOTIFY changed)

   public:
   enum Kind
   {
      WeekRow = 0,
      DayRow = 1,
      EntryRow = 2
   };

   enum Role
   {
      KindRole = Qt::UserRole + 1,
      // The week's title, the day's date or the entry's description.
      TitleRole,
      // The tag an entry sits under, and empty on every other row.
      TagRole,
      // The length of the row, as hours and minutes.
      SpentRole,
      // True on a week whose days are shown.
      OpenRole,
      // True on the last row of a week's panel, which is the week itself while it is closed.
      LastRole,
      DividesRole,
      // The first and the last day of the stretch the row covers: the week for a week, the day
      // itself for a day and for an entry logged on it.
      FirstRole,
      LastDayRole,
      // The line of log.txt an entry was read from, and zero on every other row.
      LineRole
   };

   explicit SheetModel(QObject *parent = nullptr);

   // The log and the tags it is read against, which change only when the files are read again.
   void setSource(const std::vector<Entry> &entries, const std::vector<std::string> &tags);

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   // Opens the week the row belongs to, or closes it. A row that is not a week is ignored.
   Q_INVOKABLE void toggle(int row);

   // The line of log.txt the row was read from, and zero on a row that is not an entry.
   Q_INVOKABLE int lineOf(int row) const;

   // What the day of a day row, or else the week the row belongs to, came to under each of the
   // names it was logged under, longest first: the name, what it came to as hours and minutes,
   // and how it stands against the longest of them, from nought to one. A stretch with nothing in
   // it comes back empty.
   Q_INVOKABLE QVariantList totalsOf(int row) const;

   // The same lines as totalsOf, for every day of the log.
   Q_INVOKABLE QVariantList totalsOfLog() const;

   QVariantMap tagsByWeek() const;

   // The parts of the category, each a map of the kind a category is in tagsByWeek, the largest
   // total first. A category nothing was logged under this year has none.
   Q_INVOKABLE QVariantList partsOf(const QString &category) const;

   // The stretch the row covers, as the first and the last day of it. A row of neither kind
   // covers nothing, and both come back empty.
   Q_INVOKABLE QString firstOf(int row) const;
   Q_INVOKABLE QString lastOf(int row) const;

   signals:
   void changed();

   private:
   struct Row
   {
      Kind kind = WeekRow;
      QString title;
      QString tag;
      QString spent;
      bool open = false;
      bool last = false;
      QString first;
      QString until;
      // Whether an entry of the same day follows, which is the only place a line between two rows
      // says anything: a day names itself, so it needs no line above it.
      bool divides = false;
      int line = 0;
      // The Monday of the week the row belongs to, which is what says whether it is shown.
      std::string week;

      bool operator==(const Row &) const = default;
   };

   void rebuild();

   std::vector<SheetWeek> theWeeks;
   std::vector<std::string> theTags;
   std::set<std::string> theOpen;
   // Whether the log has been read once, which is when the week in hand is opened.
   bool theStarted = false;
   std::vector<Row> theRows;
};

}  // namespace timelog
