#include "timelog/chart.hpp"

#include "timelog/civil.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace timelog
{

namespace
{

// An entry of the period, reduced to the two things the chart needs to know about it.
struct Row
{
   std::string day;
   int minutes = 0;
   bool slack = false;
   std::vector<std::string> chain;
};

std::string areaOf(const std::vector<std::string> &chain)
{
   return chain.empty() ? std::string() : chain.front();
}

std::string keyAt(const std::vector<std::string> &chain, Depth depth)
{
   return depth == Depth::Area ? areaOf(chain) : chainKey(chain);
}

// Longest first, and by name where two are the same length, so the order does not turn on which
// entry happened to be read first.
std::vector<std::pair<std::string, int>> longestFirst(const std::map<std::string, int> &total)
{
   std::vector<std::pair<std::string, int>> held(total.begin(), total.end());
   std::sort(held.begin(), held.end(), [](const auto &one, const auto &other)
             {
      if (one.second != other.second) return one.second > other.second;
      return one.first < other.first; });
   return held;
}

}  // namespace

std::vector<std::string> chainOf(const std::string &text)
{
   std::vector<std::string> pieces;
   size_t at = 0;
   while (at <= text.size())
   {
      const size_t next = text.find(": ", at);
      if (next == std::string::npos)
      {
         pieces.push_back(text.substr(at));
         break;
      }
      pieces.push_back(text.substr(at, next - at));
      at = next + 2;
   }

   // The last piece of a chain is the description of the one entry, which names nothing a series
   // could be gathered under.
   if (pieces.size() > 1) pieces.pop_back();
   if (pieces.size() > 1) return { pieces.front(), pieces.back() };
   return pieces;
}

std::string chainKey(const std::vector<std::string> &chain)
{
   std::string held;
   for (size_t at = 0; at < chain.size(); ++at)
   {
      if (at > 0) held += " / ";
      held += chain[at];
   }
   return held;
}

std::string dayLabel(const std::string &date)
{
   if (!isDate(date)) return date;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   return std::to_string(day) + " " + shortMonthName(month);
}

ChartData chartOf(const std::vector<Entry> &entries, const std::string &first, const std::string &last, Depth depth, bool countSlack, const std::vector<std::string> &hidden, const std::vector<std::string> &below)
{
   ChartData held;
   if (first.empty() || last.empty() || first > last) return held;

   for (std::string day = first; day <= last; day = shiftDate(day, 1)) held.days.push_back(day);

   std::map<std::string, size_t> place;
   for (size_t at = 0; at < held.days.size(); ++at) place.emplace(held.days[at], at);

   std::vector<Row> rows;
   for (const auto &entry : entries)
   {
      if (place.find(entry.date) == place.end()) continue;
      if (entry.slack && !countSlack) continue;
      rows.push_back(Row { entry.date, entry.minutes, entry.slack, chainOf(entry.text) });
   }

   // The colours are dealt out over the whole period rather than over what is left switched on, so
   // turning a box off does not repaint everything below it.
   std::map<std::string, int> whole;
   for (const auto &row : rows) whole[keyAt(row.chain, depth)] += row.minutes;

   std::map<std::string, int> colourOf;
   {
      int at = 0;
      for (const auto &pair : longestFirst(whole)) colourOf.emplace(pair.first, at++);
   }

   const std::set<std::string> gone(hidden.begin(), hidden.end());
   const std::set<std::string> under(below.begin(), below.end());

   // Three runs a series: the whole of it, and the part of it on each side of the axis. The side
   // is a property of the task rather than of the series, so one series can have work on both.
   struct Spent
   {
      std::vector<int> all;
      std::vector<int> up;
      std::vector<int> down;
   };

   std::map<std::string, int> shown;
   std::map<std::string, Spent> spent;
   for (const auto &row : rows)
   {
      const std::string task = chainKey(row.chain);
      if (gone.count(task) != 0) continue;
      const std::string key = keyAt(row.chain, depth);
      shown[key] += row.minutes;

      auto found = spent.find(key);
      if (found == spent.end())
      {
         const std::vector<int> empty(held.days.size(), 0);
         found = spent.emplace(key, Spent { empty, empty, empty }).first;
      }
      const size_t at = place[row.day];
      found->second.all[at] += row.minutes;
      if (under.count(task) != 0)
         found->second.down[at] += row.minutes;
      else
         found->second.up[at] += row.minutes;
   }

   for (const auto &pair : longestFirst(shown))
   {
      ChartSeries one;
      one.name = pair.first;
      one.minutes = pair.second;
      const auto colour = colourOf.find(pair.first);
      one.colour = colour == colourOf.end() ? 0 : colour->second;
      one.perDay = spent[pair.first].all;
      one.up = spent[pair.first].up;
      one.down = spent[pair.first].down;
      held.minutes += one.minutes;
      held.series.push_back(one);
   }

   for (size_t at = 0; at < held.days.size(); ++at)
   {
      int total = 0;
      int above = 0;
      int beneath = 0;
      for (const auto &one : held.series)
      {
         total += one.perDay[at];
         above += one.up[at];
         beneath += one.down[at];
         held.seriesHigh = std::max(held.seriesHigh, one.perDay[at]);
      }
      held.dayHigh = std::max(held.dayHigh, total);
      held.upHigh = std::max(held.upHigh, above);
      held.downHigh = std::max(held.downHigh, beneath);
   }

   // The tree holds everything the period has, ticked or not, so a box keeps its place while it is
   // switched off and there is something to switch back on.
   std::map<std::string, int> areas;
   std::map<std::string, std::map<std::string, int>> leaves;
   std::map<std::string, std::string> leafName;
   for (const auto &row : rows)
   {
      const std::string area = areaOf(row.chain);
      const std::string key = chainKey(row.chain);
      areas[area] += row.minutes;
      leaves[area][key] += row.minutes;
      leafName[key] = row.chain.size() > 1 ? row.chain.back() : area;
   }

   for (const auto &pair : longestFirst(areas))
   {
      ChartGroup group;
      group.name = pair.first;
      group.minutes = pair.second;
      const auto colour = colourOf.find(group.name);
      if (colour != colourOf.end()) group.colour = colour->second;

      for (const auto &child : longestFirst(leaves[group.name]))
      {
         ChartLeaf leaf;
         leaf.key = child.first;
         leaf.name = leafName[child.first];
         leaf.minutes = child.second;
         const auto tint = colourOf.find(leaf.key);
         if (tint != colourOf.end()) leaf.colour = tint->second;
         leaf.below = under.count(leaf.key) != 0;
         if (leaf.below) group.below = true;
         group.leaves.push_back(leaf);
      }

      held.tree.push_back(group);
   }

   return held;
}

}  // namespace timelog
