// The year: twelve rows, one cell per day, coloured by how much of what the day asked for
// happened.

#pragma once

#include <QAbstractListModel>
#include <QtQmlIntegration>

#include <vector>

#include "timelog/calendar.hpp"

namespace timelog
{

class YearModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   Q_PROPERTY(int count READ count NOTIFY countChanged)
   QML_UNCREATABLE("The controller owns the year.")

   public:
   enum Role
   {
      NameRole = Qt::UserRole + 1,
      // One number per day of the month up to today, each the share of what that day asked for
      // that happened, and -1 where nothing was written.
      SharesRole
   };

   explicit YearModel(QObject *parent = nullptr);

   void setMonths(std::vector<YearMonth> months);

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
   std::vector<YearMonth> theMonths;
};

}  // namespace timelog
