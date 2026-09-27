// The month: one row per day with twenty-four cells, and a line per box below it saying what it
// had against what it owed.

#pragma once

#include <QAbstractListModel>
#include <QtQmlIntegration>

#include <vector>

#include "timelog/calendar.hpp"

namespace timelog
{

class MonthModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   Q_PROPERTY(int count READ count NOTIFY countChanged)
   QML_UNCREATABLE("The controller owns the month.")

   public:
   enum Role
   {
      DateRole = Qt::UserRole + 1,
      DayRole,
      WeekdayRole,
      // Twenty-four integers of HourCell, one per hour of the day.
      HoursRole
   };

   explicit MonthModel(QObject *parent = nullptr);

   void setDays(std::vector<MonthDay> days);

   int count() const
   {
      return rowCount();
   }

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   signals:
   void countChanged();

   private:
   std::vector<MonthDay> theDays;
};

class MonthTotalsModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   Q_PROPERTY(int count READ count NOTIFY countChanged)
   QML_UNCREATABLE("The controller owns the month.")

   public:
   enum Role
   {
      LabelRole = Qt::UserRole + 1,
      DoneRole,
      WantsRole,
      ShareRole
   };

   explicit MonthTotalsModel(QObject *parent = nullptr);

   void setTotals(std::vector<MonthTotal> totals);

   int count() const
   {
      return rowCount();
   }

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   signals:
   void countChanged();

   private:
   std::vector<MonthTotal> theTotals;
};

}  // namespace timelog
