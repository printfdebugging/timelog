#include "timelog/calendar.hpp"

#include "timelog/civil.hpp"

#include <algorithm>

namespace timelog
{

namespace
{

bool anyBoxWants(const Config &config, const std::string &text)
{
   for (const auto &box : config.boxes)
   {
      const std::vector<std::string> &match = config.matchOf(box);
      if (!match.empty() && matchesAny(text, match)) return true;
   }
   return false;
}

}  // namespace

std::map<std::string, std::vector<Entry>> byDate(const std::vector<Entry> &entries)
{
   std::map<std::string, std::vector<Entry>> held;
   for (const auto &entry : entries) held[entry.date].push_back(entry);
   return held;
}

std::array<HourCell, 24> hoursOfDay(const Config &config, const std::vector<Entry> &entries)
{
   std::array<HourCell, 24> held {};
   std::array<int, 24> weight {};
   held.fill(HourCell::Blank);
   weight.fill(0);

   for (const auto &entry : entries)
   {
      const HourCell verdict = anyBoxWants(config, entry.text) ? HourCell::Good : HourCell::Bad;
      const int from = entry.start;
      const int to = entry.start + entry.minutes;
      for (int hour = 0; hour < 24; ++hour)
      {
         const int covered = std::min(to, 60 * (hour + 1)) - std::max(from, 60 * hour);
         if (covered > 0 && covered > weight[static_cast<size_t>(hour)])
         {
            weight[static_cast<size_t>(hour)] = covered;
            held[static_cast<size_t>(hour)] = verdict;
         }
      }
   }

   return held;
}

MonthGrid monthOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today)
{
   MonthGrid grid;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   grid.year = year;
   grid.month = month;
   grid.name = monthName(month);

   const std::map<std::string, std::vector<Entry>> held = byDate(entries);
   const int last = daysInMonth(year, month);

   for (int number = 1; number <= last; ++number)
   {
      const std::string when = dateString(year, month, number);
      if (when > today) continue;

      MonthDay row;
      row.date = when;
      row.day = number;
      row.weekday = shortWeekdayName(weekdayOf(when)).substr(0, 2);

      const auto found = held.find(when);
      const std::vector<Entry> mine = found == held.end() ? std::vector<Entry>() : found->second;
      row.hours = hoursOfDay(config, mine);
      grid.days.push_back(row);
   }

   for (const auto &box : config.boxes)
   {
      const int wants = Config::minutesOf(box) * static_cast<int>(grid.days.size());
      if (wants <= 0) continue;

      const std::vector<std::string> &match = config.matchOf(box);
      int done = 0;
      for (const auto &row : grid.days)
      {
         const auto found = held.find(row.date);
         if (found == held.end()) continue;
         for (const auto &entry : found->second)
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

std::optional<double> scoreOfDay(const Config &config, const std::vector<Entry> &entries)
{
   if (entries.empty()) return std::nullopt;

   int wanted = 0;
   int met = 0;
   for (const auto &box : config.boxes)
   {
      const int wants = Config::minutesOf(box);
      if (wants <= 0) continue;
      const std::vector<std::string> &match = config.matchOf(box);

      int done = 0;
      for (const auto &entry : entries)
         if (!match.empty() && matchesAny(entry.text, match)) done += entry.minutes;

      wanted += wants;
      met += std::min(done, wants);
   }

   if (wanted <= 0) return std::nullopt;
   return static_cast<double>(met) / static_cast<double>(wanted);
}

YearGrid yearOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today)
{
   YearGrid grid;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   grid.year = year;

   const std::map<std::string, std::vector<Entry>> held = byDate(entries);

   for (int number = 1; number <= 12; ++number)
   {
      YearMonth row;
      row.month = number;
      row.name = shortMonthName(number);

      const int last = daysInMonth(year, number);
      for (int which = 1; which <= last; ++which)
      {
         const std::string when = dateString(year, number, which);
         if (when > today) continue;

         YearDay cell;
         cell.date = when;
         cell.day = which;
         const auto found = held.find(when);
         if (found != held.end()) cell.share = scoreOfDay(config, found->second);
         row.days.push_back(cell);
      }

      grid.months.push_back(row);
   }

   return grid;
}

}  // namespace timelog
