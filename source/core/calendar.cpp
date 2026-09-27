#include "timelog/calendar.hpp"

#include "timelog/civil.hpp"

#include <algorithm>

namespace timelog
{

MonthGrid monthOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today)
{
   MonthGrid grid;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   grid.year = year;
   grid.month = month;
   grid.name = monthName(month);

   const std::string first = dateString(year, month, 1);
   const std::string last = std::min(dateString(year, month, daysInMonth(year, month)), today);
   if (last < first) return grid;

   for (std::string when = first; when <= last; when = shiftDate(when, 1)) grid.days += 1;

   for (const auto &box : config.boxes)
   {
      const int wants = Config::minutesOf(box) * grid.days;
      if (wants <= 0) continue;

      const std::vector<std::string> &match = config.matchOf(box);
      int done = 0;
      for (const auto &entry : entries)
      {
         if (entry.date < first || entry.date > last) continue;
         if (!match.empty() && matchesAny(entry.text, match)) done += entry.minutes;
      }

      MonthTotal total;
      total.label = config.labelOf(box);
      total.done = done;
      total.wants = wants;
      grid.totals.push_back(total);
   }

   return grid;
}

}  // namespace timelog
