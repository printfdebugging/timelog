#include "timelog/reportmodel.hpp"

#include "timelog/chart.hpp"
#include "timelog/civil.hpp"

#include <algorithm>

namespace timelog
{

ReportModel::ReportModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ReportModel::setSource(const Config &config, std::vector<Entry> entries)
{
   theConfig = config;
   theEntries = std::move(entries);

   // A category the configuration named a server for is the only thing this page can do anything
   // with, so the first of them is what it opens on.
   const QStringList named = categories();
   if (theCategory.empty() || !named.contains(QString::fromStdString(theCategory)))
      theCategory = named.isEmpty() ? std::string() : named.first().toStdString();

   rebuild();
}

void ReportModel::setDate(const std::string &date)
{
   if (date == theDate) return;
   theDate = date;
   rebuild();
}

void ReportModel::setSpan(int span)
{
   const int wanted = std::max(0, std::min(2, span));
   if (wanted == theSpan) return;
   theSpan = wanted;
   emit periodChanged();
   rebuild();
}

void ReportModel::setCategory(const QString &category)
{
   if (category.toStdString() == theCategory) return;
   theCategory = category.toStdString();
   rebuild();
}

QStringList ReportModel::categories() const
{
   QStringList held;
   for (const auto &target : theConfig.servers) held.append(QString::fromStdString(target.category));
   return held;
}

void ReportModel::bounds(std::string *first, std::string *last) const
{
   if (theDate.empty() || !isDate(theDate))
   {
      first->clear();
      last->clear();
      return;
   }

   if (theSpan == 0)
   {
      *first = theDate;
      *last = theDate;
      return;
   }

   if (theSpan == 1)
   {
      // A week runs Monday to Sunday, which is the week a timesheet is kept in.
      const int weekday = weekdayOf(theDate);
      *first = shiftDate(theDate, -((weekday + 6) % 7));
      *last = shiftDate(*first, 6);
      return;
   }

   int year = 0, month = 0, day = 0;
   splitDate(theDate, &year, &month, &day);
   *first = dateString(year, month, 1);
   *last = dateString(year, month, daysInMonth(year, month));
}

void ReportModel::rebuild()
{
   std::string first;
   std::string last;
   bounds(&first, &last);

   beginResetModel();
   theReport = theCategory.empty() || first.empty() ? Report() : buildReport(theConfig, theEntries, theCategory, first, last);
   if (theReport.category.empty())
   {
      theReport.category = theCategory;
      theReport.first = first;
      theReport.last = last;
   }
   endResetModel();

   emit reportChanged();
}

QString ReportModel::periodText() const
{
   if (theReport.first.empty()) return QString();
   int year = 0, month = 0, day = 0;
   splitDate(theReport.first, &year, &month, &day);

   if (theSpan == 0) return QStringLiteral("%1 %2").arg(QString::fromStdString(dayLabel(theReport.first)), QString::number(year));
   if (theSpan == 2) return QStringLiteral("%1 %2").arg(QString::fromStdString(monthName(month)), QString::number(year));

   int lastYear = 0, lastMonth = 0, lastDay = 0;
   splitDate(theReport.last, &lastYear, &lastMonth, &lastDay);
   return QStringLiteral("%1 to %2 %3").arg(QString::fromStdString(dayLabel(theReport.first)), QString::fromStdString(dayLabel(theReport.last)), QString::number(lastYear));
}

QString ReportModel::totalText() const
{
   int minutes = 0;
   for (const auto &day : theReport.days)
      for (const auto &line : day.lines) minutes += line.minutes;
   return QString::fromStdString(spanText(minutes));
}

QString ReportModel::address() const
{
   const ServerTarget *target = theConfig.serverFor(theCategory);
   if (target == nullptr) return QString();
   const std::string url = fromEnvironment(target->url);
   if (url.empty()) return QString();
   std::string verb = fromEnvironment(target->method);
   if (verb.empty()) verb = "POST";
   return QStringLiteral("%1 %2").arg(QString::fromStdString(verb), QString::fromStdString(url));
}

QString ReportModel::dateAfter(int by) const
{
   if (theDate.empty()) return QString();
   if (theSpan == 0) return QString::fromStdString(shiftDate(theDate, by));
   if (theSpan == 1) return QString::fromStdString(shiftDate(theDate, by * 7));

   int year = 0, month = 0, day = 0;
   splitDate(theDate, &year, &month, &day);
   int moved = year * 12 + (month - 1) + by;
   const int wantedYear = moved / 12;
   const int wantedMonth = moved % 12 + 1;
   return QString::fromStdString(dateString(wantedYear, wantedMonth, std::min(day, daysInMonth(wantedYear, wantedMonth))));
}

int ReportModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theReport.days.size());
}

QVariant ReportModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theReport.days.size())) return QVariant();
   const ReportDay &day = theReport.days[static_cast<size_t>(index.row())];

   switch (role)
   {
      case DateRole:
         return QString::fromStdString(day.date);
      case DayRole:
         return QStringLiteral("%1 %2").arg(QString::fromStdString(shortWeekdayName(weekdayOf(day.date))), QString::fromStdString(dayLabel(day.date)));
      case BodyRole:
         return QString::fromStdString(day.body);
      case SpentRole:
      {
         int minutes = 0;
         for (const auto &line : day.lines) minutes += line.minutes;
         return QString::fromStdString(spanText(minutes));
      }
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> ReportModel::roleNames() const
{
   return {
      { DateRole, "date" },
      { DayRole, "day" },
      { BodyRole, "body" },
      { SpentRole, "spent" },
   };
}

}  // namespace timelog
