#include "timelog/sheetmodel.hpp"

#include <QVariantMap>

#include <algorithm>

namespace timelog
{

namespace
{

QVariantList linesOf(const std::vector<SheetDay> &days)
{
   QVariantList found;
   const std::vector<TopTotal> totals = topTotals(days);
   const int longest = totals.empty() ? 0 : totals.front().minutes;

   for (const auto &one : totals)
   {
      QVariantMap line;
      line["name"] = QString::fromStdString(one.name);
      line["spent"] = QString::fromStdString(durationText(one.minutes));
      // A bar is the row against the longest row, which is the only comparison left to draw.
      line["share"] = longest > 0 ? static_cast<double>(one.minutes) / longest : 0.0;
      found.append(line);
   }
   return found;
}

}  // namespace

SheetModel::SheetModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void SheetModel::setSource(const std::vector<Entry> &entries, const std::vector<std::string> &tags)
{
   theWeeks = sheetOf(entries, tags);

   // A week that has gone from the log takes its open state with it, so a week that comes back
   // opens closed like any other.
   std::set<std::string> held;
   for (const auto &week : theWeeks)
      if (theOpen.count(week.first) > 0) held.insert(week.first);
   theOpen = held;

   // The week in hand is the one being written to, so it is open the first time the log is read.
   // After that it is whatever it was last left as, closed included.
   if (!theStarted && !theWeeks.empty())
   {
      theOpen.insert(theWeeks.front().first);
      theStarted = true;
   }

   rebuild();
}

void SheetModel::rebuild()
{
   beginResetModel();
   theRows.clear();

   for (const auto &week : theWeeks)
   {
      Row one;
      one.kind = WeekRow;
      one.first = QString::fromStdString(week.first);
      one.until = QString::fromStdString(week.last);
      one.title = QString::fromStdString(week.title);
      one.spent = QString::fromStdString(durationText(week.minutes));
      one.open = theOpen.count(week.first) > 0;
      one.week = week.first;
      theRows.push_back(one);

      if (!one.open) continue;

      for (const auto &day : week.days)
      {
         Row header;
         header.kind = DayRow;
         header.first = QString::fromStdString(day.date);
         header.until = header.first;
         header.title = QString::fromStdString(day.label);
         header.spent = QString::fromStdString(durationText(day.minutes));
         header.week = week.first;
         theRows.push_back(header);

         for (const auto &entry : day.entries)
         {
            Row row;
            row.kind = EntryRow;
            row.first = QString::fromStdString(day.date);
            row.until = row.first;
            row.title = QString::fromStdString(entry.description);
            row.tag = QString::fromStdString(entry.tag);
            row.spent = QString::fromStdString(durationText(entry.minutes));
            row.line = entry.line;
            row.week = week.first;
            theRows.push_back(row);
         }
      }
   }

   // The last row of a week closes its panel off, and a week with nothing shown under it is its
   // own last row.
   for (size_t at = 0; at < theRows.size(); ++at)
   {
      theRows[at].last = at + 1 == theRows.size() || theRows[at + 1].kind == WeekRow;
      theRows[at].divides = at + 1 < theRows.size() && theRows[at + 1].kind == EntryRow;
   }

   endResetModel();
   emit changed();
}

int SheetModel::rowCount(const QModelIndex &parent) const
{
   if (parent.isValid()) return 0;
   return static_cast<int>(theRows.size());
}

QVariant SheetModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theRows.size())) return QVariant();
   const Row &row = theRows[static_cast<size_t>(index.row())];

   switch (role)
   {
      case KindRole:
         return static_cast<int>(row.kind);
      case TitleRole:
         return row.title;
      case TagRole:
         return row.tag;
      case SpentRole:
         return row.spent;
      case OpenRole:
         return row.open;
      case LastRole:
         return row.last;
      case DividesRole:
         return row.divides;
      case FirstRole:
         return row.first;
      case LastDayRole:
         return row.until;
      case LineRole:
         return row.line;
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> SheetModel::roleNames() const
{
   return {
      { KindRole, "kind" },
      { TitleRole, "title" },
      { TagRole, "tag" },
      { SpentRole, "spent" },
      { OpenRole, "open" },
      { LastRole, "last" },
      { DividesRole, "divides" },
      { FirstRole, "firstDay" },
      { LastDayRole, "lastDay" },
      { LineRole, "line" },
   };
}

void SheetModel::toggle(int row)
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return;
   const Row &one = theRows[static_cast<size_t>(row)];
   if (one.kind != WeekRow) return;

   if (theOpen.count(one.week) > 0)
      theOpen.erase(one.week);
   else
      theOpen.insert(one.week);

   rebuild();
}

QString SheetModel::firstOf(int row) const
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return QString();
   return theRows[static_cast<size_t>(row)].first;
}

QString SheetModel::lastOf(int row) const
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return QString();
   return theRows[static_cast<size_t>(row)].until;
}

QVariantList SheetModel::totalsOf(int row) const
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return QVariantList();

   const Row &asked = theRows[static_cast<size_t>(row)];
   const auto held = std::find_if(theWeeks.begin(), theWeeks.end(), [&asked](const SheetWeek &one)
                                  { return one.first == asked.week; });
   if (held == theWeeks.end()) return QVariantList();

   std::vector<SheetDay> days = held->days;
   if (asked.kind == DayRow)
   {
      const std::string date = asked.first.toStdString();
      std::erase_if(days, [&date](const SheetDay &one) { return one.date != date; });
   }

   return linesOf(days);
}

QVariantList SheetModel::totalsOfLog() const
{
   std::vector<SheetDay> days;
   for (const auto &week : theWeeks) days.insert(days.end(), week.days.begin(), week.days.end());

   return linesOf(days);
}

int SheetModel::lineOf(int row) const
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return 0;
   return theRows[static_cast<size_t>(row)].line;
}

}  // namespace timelog
