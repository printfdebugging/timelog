#include "timelog/yearmodel.hpp"

#include <QVariantList>

namespace timelog
{

YearModel::YearModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void YearModel::setMonths(std::vector<YearMonth> months)
{
   beginResetModel();
   theMonths = std::move(months);
   endResetModel();
   emit countChanged();
}

int YearModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theMonths.size());
}

QVariant YearModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theMonths.size())) return QVariant();
   const YearMonth &month = theMonths[static_cast<size_t>(index.row())];

   switch (role)
   {
      case NameRole:
         return QString::fromStdString(month.name);
      case SharesRole:
      {
         QVariantList held;
         held.reserve(static_cast<qsizetype>(month.days.size()));
         for (const auto &day : month.days) held.append(day.share.has_value() ? *day.share : -1.0);
         return held;
      }
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> YearModel::roleNames() const
{
   return {
      { NameRole, "name" },
      { SharesRole, "shares" },
   };
}

}  // namespace timelog
