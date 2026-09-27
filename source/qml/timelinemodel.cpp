#include "timelog/timelinemodel.hpp"

#include <algorithm>

namespace timelog
{

TimelineModel::TimelineModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void TimelineModel::setRows(std::vector<TimelineRow> rows)
{
   beginResetModel();
   theRows = std::move(rows);
   endResetModel();
   emit countChanged();
}

int TimelineModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theRows.size());
}

QVariant TimelineModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theRows.size())) return QVariant();
   const TimelineRow &row = theRows[static_cast<size_t>(index.row())];
   const bool isBox = row.kind == TimelineRow::Kind::Box;

   switch (role)
   {
      case IsBoxRole:
         return isBox;
      case LabelRole:
         return QString::fromStdString(row.label);
      case TextRole:
         return QString::fromStdString(row.text);
      case LineRole:
         return row.line;
      case ClockRole:
         return isBox ? QString() : QString::fromStdString(clockText(row.endMinute));
      case SpanRole:
         return QString::fromStdString(spanText(isBox ? row.logged : row.minutes));
      case LoggedRole:
         return QString::fromStdString(spanText(row.logged));
      case WantsRole:
         return QString::fromStdString(spanText(row.wants));
      case ShareRole:
         return row.wants > 0 ? std::min(1.0, static_cast<double>(row.logged) / row.wants) : 1.0;
      case StatusRole:
         return static_cast<int>(row.status);
      case VerdictRole:
         return static_cast<int>(row.verdict);
      case EdgeRole:
         return static_cast<int>(row.edge);
      case OpensRole:
         return row.opens;
      case CurrentRole:
         return row.current;
      case SlackRole:
         return row.slack;
      case BoxIndexRole:
         return row.boxIndex;
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> TimelineModel::roleNames() const
{
   return {
      { IsBoxRole, "isBox" },
      { LabelRole, "label" },
      { TextRole, "text" },
      { LineRole, "line" },
      { ClockRole, "clock" },
      { SpanRole, "span" },
      { LoggedRole, "logged" },
      { WantsRole, "wants" },
      { ShareRole, "share" },
      { StatusRole, "status" },
      { VerdictRole, "verdict" },
      { EdgeRole, "edge" },
      { OpensRole, "opens" },
      { CurrentRole, "current" },
      { SlackRole, "slack" },
      { BoxIndexRole, "boxIndex" },
   };
}

}  // namespace timelog
