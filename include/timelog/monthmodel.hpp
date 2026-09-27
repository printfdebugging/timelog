// The month: a line per box saying what it had against what it owed.

#pragma once

#include <QAbstractListModel>
#include <QtQmlIntegration>

#include <vector>

#include "timelog/calendar.hpp"

namespace timelog
{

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
