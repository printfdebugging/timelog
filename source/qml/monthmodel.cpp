#include "timelog/monthmodel.hpp"

#include <QVariantList>

#include <algorithm>

#include "timelog/day.hpp"

namespace timelog
{

MonthModel::MonthModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void MonthModel::setDays(std::vector<MonthDay> days)
{
   beginResetModel();
   theDays = std::move(days);
   endResetModel();
   emit countChanged();
}

int MonthModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theDays.size());
}

QVariant MonthModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theDays.size())) return QVariant();
   const MonthDay &day = theDays[static_cast<size_t>(index.row())];

   switch (role)
   {
      case DateRole:
         return QString::fromStdString(day.date);
      case DayRole:
         return day.day;
      case WeekdayRole:
         return QString::fromStdString(day.weekday);
      case HoursRole:
      {
         QVariantList held;
         held.reserve(24);
         for (const auto cell : day.hours) held.append(static_cast<int>(cell));
         return held;
      }
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> MonthModel::roleNames() const
{
   return {
      { DateRole, "date" },
      { DayRole, "day" },
      { WeekdayRole, "weekday" },
      { HoursRole, "hours" },
   };
}

MonthTotalsModel::MonthTotalsModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void MonthTotalsModel::setTotals(std::vector<MonthTotal> totals)
{
   beginResetModel();
   theTotals = std::move(totals);
   endResetModel();
   emit countChanged();
}

int MonthTotalsModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theTotals.size());
}

QVariant MonthTotalsModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theTotals.size())) return QVariant();
   const MonthTotal &total = theTotals[static_cast<size_t>(index.row())];

   switch (role)
   {
      case LabelRole:
         return QString::fromStdString(total.label);
      case DoneRole:
         return QString::fromStdString(spanText(total.done));
      case WantsRole:
         return QString::fromStdString(spanText(total.wants));
      case ShareRole:
         return total.wants > 0 ? std::min(1.0, static_cast<double>(total.done) / total.wants) : 1.0;
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> MonthTotalsModel::roleNames() const
{
   return {
      { LabelRole, "label" },
      { DoneRole, "done" },
      { WantsRole, "wants" },
      { ShareRole, "share" },
   };
}

}  // namespace timelog
