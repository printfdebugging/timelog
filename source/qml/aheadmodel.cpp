#include "timelog/aheadmodel.hpp"

namespace timelog
{

AheadModel::AheadModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void AheadModel::setRows(std::vector<AheadRow> rows)
{
   beginResetModel();
   theRows = std::move(rows);
   endResetModel();
   emit countChanged();
}

int AheadModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theRows.size());
}

QVariant AheadModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theRows.size())) return QVariant();
   const AheadRow &row = theRows[static_cast<size_t>(index.row())];

   switch (role)
   {
      // A day that runs past midnight keeps counting, so the clock is taken modulo a day here
      // rather than in the arithmetic, where the total is what matters.
      case ClockRole:
         return QString::fromStdString(clockText(row.at % 1440));
      case LabelRole:
         return QString::fromStdString(row.label);
      case SpanRole:
         return row.pinned ? QString() : QString::fromStdString(spanText(row.minutes));
      case PinnedRole:
         return row.pinned;
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> AheadModel::roleNames() const
{
   return {
      { ClockRole, "clock" },
      { LabelRole, "label" },
      { SpanRole, "span" },
      { PinnedRole, "pinned" },
   };
}

}  // namespace timelog
