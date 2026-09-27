#include "timelog/chartmodel.hpp"

#include <algorithm>

namespace timelog
{

ChartModel::ChartModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

void ChartModel::setSource(std::vector<Entry> entries, std::string first, std::string last)
{
   theEntries = std::move(entries);
   theFirst = std::move(first);
   theLast = std::move(last);
   rebuild();
}

void ChartModel::setDepth(int depth)
{
   const Depth wanted = depth == 1 ? Depth::Task : Depth::Area;
   if (wanted == theDepth) return;
   theDepth = wanted;
   // A task key means the same thing at either depth, so what was switched off stays switched off.
   rebuild();
   emit askedChanged();
}

void ChartModel::setCountSlack(bool counted)
{
   if (counted == theCountSlack) return;
   theCountSlack = counted;
   rebuild();
   emit askedChanged();
}

std::vector<std::string> ChartModel::everyKey() const
{
   std::vector<std::string> held;
   for (const auto &group : theChart.tree)
      for (const auto &leaf : group.leaves) held.push_back(leaf.key);
   return held;
}

bool ChartModel::isOn(const Line &line) const
{
   for (const auto &key : line.keys)
      if (std::find(theHidden.begin(), theHidden.end(), key) == theHidden.end()) return true;
   return false;
}

void ChartModel::rebuild()
{
   beginResetModel();

   theChart = chartOf(theEntries, theFirst, theLast, theDepth, theCountSlack, theHidden, theBelow);

   theLines.clear();
   for (const auto &group : theChart.tree)
   {
      Line head;
      head.group = true;
      head.name = group.name;
      head.minutes = group.minutes;
      head.colour = group.colour;
      for (const auto &leaf : group.leaves) head.keys.push_back(leaf.key);
      // A group of one task says the same thing twice, so only the group is drawn and its box
      // stands for the task under it. The one row then carries whichever of the two the depth in
      // hand gave a band to.
      if (group.leaves.size() == 1 && head.colour < 0) head.colour = group.leaves.front().colour;
      theLines.push_back(head);
      if (group.leaves.size() == 1) continue;

      for (const auto &leaf : group.leaves)
      {
         Line line;
         line.name = leaf.name;
         line.minutes = leaf.minutes;
         line.colour = leaf.colour;
         line.keys.push_back(leaf.key);
         theLines.push_back(line);
      }
   }

   endResetModel();
   emit chartChanged();
}

void ChartModel::toggle(int row)
{
   if (row < 0 || row >= static_cast<int>(theLines.size())) return;
   const Line line = theLines[static_cast<size_t>(row)];

   if (isOn(line))
   {
      for (const auto &key : line.keys)
         if (std::find(theHidden.begin(), theHidden.end(), key) == theHidden.end()) theHidden.push_back(key);
   }
   else
   {
      for (const auto &key : line.keys)
         theHidden.erase(std::remove(theHidden.begin(), theHidden.end(), key), theHidden.end());
   }

   rebuild();
}

void ChartModel::toggleSide(int row)
{
   if (row < 0 || row >= static_cast<int>(theLines.size())) return;
   const Line line = theLines[static_cast<size_t>(row)];

   // A group goes to the side it is not already wholly on, so one press on it takes everything
   // under it over and the next brings all of it back.
   bool sendDown = false;
   for (const auto &key : line.keys)
      if (std::find(theBelow.begin(), theBelow.end(), key) == theBelow.end()) sendDown = true;

   for (const auto &key : line.keys)
   {
      const auto found = std::find(theBelow.begin(), theBelow.end(), key);
      if (sendDown && found == theBelow.end()) theBelow.push_back(key);
      if (!sendDown && found != theBelow.end()) theBelow.erase(found);
   }

   rebuild();
}

void ChartModel::toggleEverything()
{
   // With anything at all switched off, the press brings the whole period back.
   if (!theHidden.empty())
      theHidden.clear();
   else
      theHidden = everyKey();
   rebuild();
}

QString ChartModel::totalText() const
{
   return QString::fromStdString(spanText(theChart.minutes));
}

QString ChartModel::averageText() const
{
   if (theChart.days.empty()) return QString();
   return QString::fromStdString(spanText(theChart.minutes / static_cast<int>(theChart.days.size())));
}

QString ChartModel::periodText() const
{
   if (theChart.days.empty()) return QString();
   return QString::fromStdString(dayLabel(theChart.days.front()) + " to " + dayLabel(theChart.days.back()));
}

int ChartModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theLines.size());
}

QVariant ChartModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theLines.size())) return QVariant();
   const Line &line = theLines[static_cast<size_t>(index.row())];

   switch (role)
   {
      case IsGroupRole:
         return line.group;
      case NameRole:
         return QString::fromStdString(line.name);
      case SpentRole:
         return QString::fromStdString(spanText(line.minutes));
      case ColourRole:
         return line.colour;
      case OnRole:
         return isOn(line);
      case PartialRole:
      {
         if (!line.group) return false;
         int off = 0;
         for (const auto &key : line.keys)
            if (std::find(theHidden.begin(), theHidden.end(), key) != theHidden.end()) off += 1;
         return off > 0 && off < static_cast<int>(line.keys.size());
      }
      case BelowRole:
      {
         for (const auto &key : line.keys)
            if (std::find(theBelow.begin(), theBelow.end(), key) != theBelow.end()) return true;
         return false;
      }
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> ChartModel::roleNames() const
{
   return {
      { IsGroupRole, "isGroup" },
      { NameRole, "name" },
      { SpentRole, "spent" },
      { ColourRole, "colour" },
      { OnRole, "on" },
      { PartialRole, "partial" },
      { BelowRole, "below" },
   };
}

}  // namespace timelog
