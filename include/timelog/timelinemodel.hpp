// The day view's rows: a box line for each box, the entries of the day under the box they belong
// to, and the bracket that runs down the left edge.

#pragma once

#include <QAbstractListModel>
#include <QtQmlIntegration>

#include <vector>

#include "timelog/day.hpp"

namespace timelog
{

class TimelineModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   Q_PROPERTY(int count READ count NOTIFY countChanged)
   QML_UNCREATABLE("The controller owns the day view's rows.")

   public:
   enum Role
   {
      // True on a box line and false on an entry line.
      IsBoxRole = Qt::UserRole + 1,
      LabelRole,
      TextRole,
      LineRole,
      ClockRole,
      SpanRole,
      LoggedRole,
      WantsRole,
      // How much of the box has been logged, as a fraction of one, clamped to one.
      ShareRole,
      // The box status, as an integer of BoxStatus.
      StatusRole,
      // The verdict on an entry, as an integer of Verdict.
      VerdictRole,
      // Where the bracket stands, as an integer of TimelineRow::Edge.
      EdgeRole,
      OpensRole,
      CurrentRole,
      SlackRole,
      BoxIndexRole
   };

   explicit TimelineModel(QObject *parent = nullptr);

   void setRows(std::vector<TimelineRow> rows);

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
   std::vector<TimelineRow> theRows;
};

}  // namespace timelog
