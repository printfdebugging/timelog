#include "timelog/breakdownmodel.hpp"

#include "timelog/chart.hpp"
#include "timelog/store.hpp"

#include <algorithm>
#include <cmath>

namespace timelog
{

namespace
{

// A share reads as a whole number where it is big enough to have one, and to a decimal place
// below that, because nought per cent of an hour is not nought.
QString percent(double share)
{
   const double out = share * 100;
   if (out <= 0) return QStringLiteral("0%");
   if (out < 10) return QString::number(out, 'f', 1) + "%";
   return QString::number(std::lround(out)) + "%";
}

}  // namespace

BreakdownModel::BreakdownModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void BreakdownModel::setSource(std::vector<Entry> entries)
{
   theEntries = std::move(entries);
   rebuild();
}

void BreakdownModel::setDate(const std::string &date)
{
   if (date == theDate) return;
   theDate = date;
   rebuild();
}

void BreakdownModel::setSpan(int span)
{
   const Period wanted = static_cast<Period>(std::max(0, std::min(3, span)));
   if (wanted == theSpan) return;
   theSpan = wanted;
   emit periodChanged();
   rebuild();
}

void BreakdownModel::rebuild()
{
   std::string first;
   std::string last;
   periodOf(theDate, theSpan, &first, &last);

   // A period that has not finished is cut off at today. Days that have not happened cannot have
   // been logged, and counting them as time nothing claimed would drown everything that was.
   const std::string today = Store::todayString();
   if (!last.empty() && last > today) last = today;

   beginResetModel();
   theBreakdown = breakdownOf(theEntries, first, last);

   const double largest = theBreakdown.groups.empty() ? 0 : theBreakdown.groups.front().minutes;
   const auto bar = [largest](int minutes)
   { return largest > 0 ? minutes / largest : 0.0; };

   theLines.clear();
   for (const auto &group : theBreakdown.groups)
   {
      theLines.push_back(Line { true, group.name, group.minutes, group.share, bar(group.minutes) });

      // A row whose name is the group's own says the same thing twice, so the group stands alone.
      // A group with one row of a different name still names it, because what that one thing was is
      // the whole of what the page is for.
      if (group.rows.size() == 1 && group.rows.front().name == group.name) continue;
      for (const auto &row : group.rows) theLines.push_back(Line { false, row.name, row.minutes, row.share, bar(row.minutes) });
   }
   endResetModel();

   emit breakdownChanged();
}

QString BreakdownModel::periodText() const
{
   if (theBreakdown.first.empty()) return QString();
   int year = 0, month = 0, day = 0;
   splitDate(theBreakdown.first, &year, &month, &day);

   if (theSpan == Period::Year) return QString::number(year);
   if (theSpan == Period::Month) return QStringLiteral("%1 %2").arg(QString::fromStdString(monthName(month)), QString::number(year));
   if (theSpan == Period::Day) return QStringLiteral("%1 %2").arg(QString::fromStdString(dayLabel(theBreakdown.first)), QString::number(year));

   int lastYear = 0, lastMonth = 0, lastDay = 0;
   splitDate(theBreakdown.last, &lastYear, &lastMonth, &lastDay);
   return QStringLiteral("%1 to %2 %3").arg(QString::fromStdString(dayLabel(theBreakdown.first)), QString::fromStdString(dayLabel(theBreakdown.last)), QString::number(lastYear));
}

QString BreakdownModel::totalText() const
{
   return QString::fromStdString(spanText(theBreakdown.minutes));
}

QString BreakdownModel::unloggedText() const
{
   return QString::fromStdString(spanText(theBreakdown.unlogged));
}

QString BreakdownModel::unloggedShare() const
{
   return percent(theBreakdown.unloggedShare);
}

QString BreakdownModel::lastText() const
{
   if (theBreakdown.last.empty()) return QString();
   return QString::fromStdString(dayLabel(theBreakdown.last));
}

QString BreakdownModel::dateAfter(int by) const
{
   return QString::fromStdString(periodStep(theDate, theSpan, by));
}

int BreakdownModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theLines.size());
}

QVariant BreakdownModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theLines.size())) return QVariant();
   const Line &line = theLines[static_cast<size_t>(index.row())];

   switch (role)
   {
      case IsGroupRole:
         return line.group;
      case NameRole:
         return QString::fromStdString(line.name);
      case SpentRole:
         return QString::fromStdString(spanText(line.minutes));
      case ShareTextRole:
         return percent(line.share);
      case BarRole:
         return line.bar;
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> BreakdownModel::roleNames() const
{
   return {
      { IsGroupRole, "isGroup" },
      { NameRole, "name" },
      { SpentRole, "spent" },
      { ShareTextRole, "shareText" },
      { BarRole, "bar" },
   };
}

}  // namespace timelog
