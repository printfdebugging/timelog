#include "timelog/sheetmodel.hpp"

#include "timelog/civil.hpp"
#include "timelog/store.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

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

// Whole hours, so half a year of weeks fits across the page. A week with less than half an hour
// in it shows a dot, so it still reads as more than nothing.
QString hoursText(int minutes)
{
   if (minutes == 0) return "-";
   const long hours = std::lround(minutes / 60.0);
   return hours == 0 ? QString(".") : QString::number(hours);
}

// A row of the stats table: the name, a cell for each of the weeks named by their Mondays, and
// the total of the year.
QVariantMap tableRowOf(const TagWeeks &tag, const std::vector<std::string> &mondays, const std::string &today)
{
   const int longest = *std::max_element(tag.minutes.begin(), tag.minutes.end());

   QVariantList cells;
   for (size_t at = 0; at < mondays.size(); ++at)
   {
      const int minutes = tag.minutes[at];
      const int entries = tag.entries[at];

      // A week that has not started yet is left blank.
      QVariantMap cell;
      cell["text"] = mondays[at] > today ? QString() : hoursText(minutes);
      cell["share"] = longest > 0 ? static_cast<double>(minutes) / longest : 0.0;
      cell["tip"] = QString("week %1, %2, %3 %4")
                        .arg(weekNumber(mondays[at]))
                        .arg(QString::fromStdString(durationText(minutes)))
                        .arg(entries)
                        .arg(entries == 1 ? "entry" : "entries");
      cells.append(cell);
   }

   const int total = std::accumulate(tag.minutes.begin(), tag.minutes.end(), 0);

   QVariantMap row;
   row["name"] = QString::fromStdString(tag.name);
   row["cells"] = cells;
   row["total"] = hoursText(total);
   row["totalTip"] = QString("the year, %1").arg(QString::fromStdString(durationText(total)));
   return row;
}

}  // namespace

SheetModel::SheetModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void SheetModel::setSource(const std::vector<Entry> &entries, const std::vector<std::string> &tags)
{
   theWeeks = sheetOf(entries, tags);
   theTags = tags;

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
   std::vector<Row> rows;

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
      rows.push_back(one);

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
         rows.push_back(header);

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
            rows.push_back(row);
         }
      }
   }

   // The last row of a week closes its panel off, and a week with nothing shown under it is its
   // own last row.
   for (size_t at = 0; at < rows.size(); ++at)
   {
      rows[at].last = at + 1 == rows.size() || rows[at + 1].kind == WeekRow;
      rows[at].divides = at + 1 < rows.size() && rows[at + 1].kind == EntryRow;
   }

   // A write changes the rows of one week, so the view is told about the stretch between the rows
   // that stayed the same at the top and at the bottom, and keeps every other row it has drawn.
   size_t head = 0;
   while (head < rows.size() && head < theRows.size() && rows[head] == theRows[head]) head += 1;
   size_t tail = 0;
   while (tail < rows.size() - head && tail < theRows.size() - head && rows[rows.size() - 1 - tail] == theRows[theRows.size() - 1 - tail]) tail += 1;

   const int was = static_cast<int>(theRows.size() - head - tail);
   const int now = static_cast<int>(rows.size() - head - tail);
   const int from = static_cast<int>(head);

   if (was > now)
   {
      beginRemoveRows(QModelIndex(), from + now, from + was - 1);
      theRows.erase(theRows.begin() + from + now, theRows.begin() + from + was);
      endRemoveRows();
   }
   if (now > was)
   {
      beginInsertRows(QModelIndex(), from + was, from + now - 1);
      theRows.insert(theRows.begin() + from + was, rows.begin() + from + was, rows.begin() + from + now);
      endInsertRows();
   }

   const int kept = std::min(was, now);
   if (kept > 0)
   {
      std::copy(rows.begin() + from, rows.begin() + from + kept, theRows.begin() + from);
      emit dataChanged(index(from), index(from + kept - 1));
   }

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
      std::erase_if(days, [&date](const SheetDay &one)
                    { return one.date != date; });
   }

   return linesOf(days);
}

QVariantList SheetModel::totalsOfLog() const
{
   std::vector<SheetDay> days;
   for (const auto &week : theWeeks) days.insert(days.end(), week.days.begin(), week.days.end());

   return linesOf(days);
}

QVariantMap SheetModel::tagsByWeek() const
{
   const std::string today = Store::todayString();
   int year = 0, month = 0, day = 0;
   splitDate(today, &year, &month, &day);
   const std::vector<std::string> mondays = weeksOfYear(year);

   // A week is named for the month its Thursday falls in, which is the month most of its days
   // are in.
   QVariantList weeks;
   int lastMonth = 0;
   for (const auto &monday : mondays)
   {
      splitDate(shiftDate(monday, 3), &year, &month, &day);

      QVariantMap week;
      week["month"] = month == lastMonth ? QString() : QString::fromStdString(shortMonthName(month));
      weeks.append(week);
      lastMonth = month;
   }

   QVariantList rows;
   for (const auto &tag : tagWeeks(theWeeks, theTags, mondays))
   {
      QVariantMap row = tableRowOf(tag, mondays, today);
      row["parts"] = static_cast<int>(tag.parts.size());
      rows.append(row);
   }

   return { { "weeks", weeks }, { "rows", rows } };
}

QVariantList SheetModel::partsOf(const QString &category) const
{
   const std::string today = Store::todayString();
   int year = 0, month = 0, day = 0;
   splitDate(today, &year, &month, &day);
   const std::vector<std::string> mondays = weeksOfYear(year);

   QVariantList parts;
   for (const auto &tag : tagWeeks(theWeeks, theTags, mondays))
   {
      if (tag.name != category.toStdString()) continue;
      for (const auto &part : tag.parts) parts.append(tableRowOf(part, mondays, today));
   }
   return parts;
}

int SheetModel::lineOf(int row) const
{
   if (row < 0 || row >= static_cast<int>(theRows.size())) return 0;
   return theRows[static_cast<size_t>(row)].line;
}

}  // namespace timelog
