// The legend, which is also the control. Every row is a group or one of the tasks under it, with
// the time it accounts for over the period and a box that takes it off the chart.

#pragma once

#include <QAbstractListModel>
#include <QStringList>
#include <QtQmlIntegration>

#include <string>
#include <vector>

#include "timelog/chart.hpp"
#include "timelog/log.hpp"

namespace timelog
{

class ChartModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the chart.")

   Q_PROPERTY(int depth READ depth WRITE setDepth NOTIFY askedChanged)
   Q_PROPERTY(bool countSlack READ countSlack WRITE setCountSlack NOTIFY askedChanged)
   Q_PROPERTY(int dayCount READ dayCount NOTIFY chartChanged)
   Q_PROPERTY(QString totalText READ totalText NOTIFY chartChanged)
   Q_PROPERTY(QString averageText READ averageText NOTIFY chartChanged)
   Q_PROPERTY(QString periodText READ periodText NOTIFY chartChanged)
   Q_PROPERTY(bool anythingHidden READ anythingHidden NOTIFY chartChanged)

   public:
   enum Role
   {
      // True on the row naming a group and false on one of the tasks under it.
      IsGroupRole = Qt::UserRole + 1,
      NameRole,
      SpentRole,
      // The place in the colour ring, and -1 on a row the depth in hand gives no series.
      ColourRole,
      // False where the row is switched off, which for a group means all of its tasks are.
      OnRole,
      // True on a group with some of its tasks off and some on.
      PartialRole,
      // True on the one row that is the only thing left showing.
      SoloRole
   };

   explicit ChartModel(QObject *parent = nullptr);

   // The entries and the period to read them over. Everything else is worked out from these.
   void setSource(std::vector<Entry> entries, std::string first, std::string last);

   int depth() const
   {
      return static_cast<int>(theDepth);
   }
   void setDepth(int depth);
   bool countSlack() const
   {
      return theCountSlack;
   }
   void setCountSlack(bool counted);

   int dayCount() const
   {
      return static_cast<int>(theChart.days.size());
   }
   QString totalText() const;
   QString averageText() const;
   QString periodText() const;
   bool anythingHidden() const
   {
      return !theHidden.empty();
   }

   // Takes the row off the chart, or puts it back. A group carries its tasks with it.
   Q_INVOKABLE void toggle(int row);
   // Leaves this row alone on the chart, and brings everything back when it is already alone.
   Q_INVOKABLE void solo(int row);
   // Brings the whole period back, or takes all of it away when none of it is hidden.
   Q_INVOKABLE void toggleEverything();

   const ChartData &chart() const
   {
      return theChart;
   }

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   signals:
   void askedChanged();
   void chartChanged();

   private:
   // One line of the legend, which is a group or one of the tasks under it.
   struct Line
   {
      bool group = false;
      std::string name;
      // The task keys the line stands for: its own on a task, all of them on a group.
      std::vector<std::string> keys;
      int minutes = 0;
      int colour = -1;
   };

   void rebuild();
   std::vector<std::string> everyKey() const;
   bool isOn(const Line &line) const;

   std::vector<Entry> theEntries;
   std::string theFirst;
   std::string theLast;
   Depth theDepth = Depth::Area;
   bool theCountSlack = false;
   std::vector<std::string> theHidden;

   ChartData theChart;
   std::vector<Line> theLines;
};

}  // namespace timelog
