// What is left of the day, laid end to end from now.

#pragma once

#include <QAbstractListModel>
#include <QtQmlIntegration>

#include <vector>

#include "timelog/day.hpp"

namespace timelog
{

class AheadModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   Q_PROPERTY(int count READ count NOTIFY countChanged)
   QML_UNCREATABLE("The controller owns the rest of the day.")

   public:
   enum Role
   {
      ClockRole = Qt::UserRole + 1,
      LabelRole,
      SpanRole,
      // True on something that happens at an hour of its own rather than on a box.
      PinnedRole
   };

   explicit AheadModel(QObject *parent = nullptr);

   void setRows(std::vector<AheadRow> rows);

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
   std::vector<AheadRow> theRows;
};

}  // namespace timelog
