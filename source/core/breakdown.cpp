#include "timelog/breakdown.hpp"

#include "timelog/chart.hpp"
#include "timelog/civil.hpp"

#include <algorithm>
#include <map>

namespace timelog
{

namespace
{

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

Breakdown breakdownOf(const std::vector<Entry> &entries, const std::string &first, const std::string &last)
{
   Breakdown held;
   if (first.empty() || last.empty() || first > last) return held;

   held.first = first;
   held.last = last;
   for (std::string day = first; day <= last; day = shiftDate(day, 1)) held.days += 1;

   std::map<std::string, int> groups;
   std::map<std::string, std::map<std::string, int>> rows;
   for (const auto &entry : entries)
   {
      if (entry.date < first || entry.date > last) continue;
      const std::vector<std::string> chain = chainOf(entry.text);
      if (chain.empty()) continue;

      // A chain of one piece stands as a group with one row of its own name, so nothing is left
      // without a place to sit.
      const std::string group = chain.front();
      const std::string row = chain.size() > 1 ? chain.back() : chain.front();
      groups[group] += entry.minutes;
      rows[group][row] += entry.minutes;
      held.minutes += entry.minutes;
   }

   // Every minute of every day of the period, which is what a share is a share of. The whole of a
   // period rather than the logged part of it, so the unlogged remainder has a share too and the
   // shares of a page add up to one.
   const double whole = static_cast<double>(held.days) * 1440;

   for (const auto &pair : longestFirst(groups))
   {
      BreakdownGroup group;
      group.name = pair.first;
      group.minutes = pair.second;
      group.share = whole > 0 ? group.minutes / whole : 0;

      for (const auto &child : longestFirst(rows[group.name]))
      {
         BreakdownRow row;
         row.name = child.first;
         row.minutes = child.second;
         row.share = whole > 0 ? row.minutes / whole : 0;
         group.rows.push_back(row);
      }

      held.groups.push_back(group);
   }

   held.unlogged = std::max(0, static_cast<int>(whole) - held.minutes);
   held.unloggedShare = whole > 0 ? held.unlogged / whole : 0;
   return held;
}

}  // namespace timelog
