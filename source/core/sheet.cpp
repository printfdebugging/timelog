#include "timelog/sheet.hpp"

#include "timelog/civil.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <utility>

namespace timelog
{

void splitEntry(const std::string &text, const std::vector<std::string> &tags, std::string *tag, std::string *description)
{
   // The longest tag wins, so an entry under "office: cool" is not filed under "office" because
   // that was listed first.
   std::string best;
   for (const auto &one : tags)
      if (one.size() > best.size() && matches(text, one)) best = one;

   if (tag != nullptr) *tag = best;
   if (description == nullptr) return;

   if (best.empty() || best.size() == text.size())
      *description = best.empty() ? text : std::string();
   else
      *description = text.substr(best.size() + 2);
}

std::vector<TopTotal> topTotals(const std::vector<SheetDay> &days)
{
   std::vector<TopTotal> found;
   for (const auto &day : days)
   {
      for (const auto &entry : day.entries)
      {
         // An entry no configured tag covers keeps the whole of its text as its description, so
         // the name is read off whichever of the two the entry has.
         const std::string name = categoryOf(entry.tag.empty() ? entry.description : entry.tag);

         auto held = std::find_if(found.begin(), found.end(), [&name](const TopTotal &one)
                                  { return one.name == name; });
         if (held == found.end())
         {
            found.push_back(TopTotal { name, entry.minutes });
            continue;
         }
         held->minutes += entry.minutes;
      }
   }

   std::stable_sort(found.begin(), found.end(), [](const TopTotal &one, const TopTotal &other)
                    { return one.minutes > other.minutes; });
   return found;
}

std::vector<std::string> weeksUpTo(const std::string &date, int count)
{
   std::string first;
   std::string last;
   periodOf(date, Period::Week, &first, &last);

   std::vector<std::string> found;
   for (int back = count - 1; back >= 0; --back) found.push_back(shiftDate(first, -7 * back));
   return found;
}

std::vector<std::string> weeksOfYear(int year)
{
   // The fourth of January is always in the first week of its year, and the twenty-eighth of
   // December always in the last.
   std::string first;
   std::string last;
   std::string ending;
   periodOf(dateString(year, 1, 4), Period::Week, &first, &last);
   periodOf(dateString(year, 12, 28), Period::Week, &ending, &last);

   std::vector<std::string> found;
   for (std::string monday = first; monday <= ending; monday = shiftDate(monday, 7)) found.push_back(monday);
   return found;
}

std::vector<TagWeeks> tagWeeks(const std::vector<SheetWeek> &weeks, const std::vector<std::string> &tags, const std::vector<std::string> &mondays)
{
   std::vector<TagWeeks> found;
   const auto rowOf = [&found](const std::string &name)
   {
      return std::find_if(found.begin(), found.end(), [&name](const TagWeeks &one)
                          { return one.name == name; });
   };

   for (const auto &tag : tags)
   {
      const std::string category = categoryOf(tag);
      if (rowOf(category) == found.end()) found.push_back(TagWeeks { category, std::vector<int>(mondays.size(), 0), std::vector<int>(mondays.size(), 0) });
   }

   for (const auto &week : weeks)
   {
      const auto column = std::find(mondays.begin(), mondays.end(), week.first);
      if (column == mondays.end()) continue;
      const auto at = static_cast<size_t>(column - mondays.begin());

      // The lines of log.txt each row took entries from, so the two halves of an entry that ran
      // through midnight are one entry.
      std::vector<std::set<int>> lines(found.size());
      for (const auto &day : week.days)
      {
         for (const auto &entry : day.entries)
         {
            const auto row = rowOf(categoryOf(entry.tag.empty() ? entry.description : entry.tag));
            if (row == found.end()) continue;
            row->minutes[at] += entry.minutes;
            lines[static_cast<size_t>(row - found.begin())].insert(entry.line);
         }
      }
      for (size_t row = 0; row < found.size(); ++row) found[row].entries[at] = static_cast<int>(lines[row].size());
   }

   return found;
}

int sinceLast(const std::vector<Entry> &entries, const std::string &date, int minute)
{
   if (entries.empty() || !isDate(date)) return 0;

   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   const long now = daysFromCivil(year, month, day) * 1440 + minute;

   // The last stamp is the latest minute the log reaches, which is not always the last entry it
   // holds: an entry that ran through midnight is two of them, and the evening half comes second.
   long ended = 0;
   for (const auto &entry : entries)
   {
      splitDate(entry.date, &year, &month, &day);
      ended = std::max(ended, daysFromCivil(year, month, day) * 1440 + endedAt(entry));
   }

   return static_cast<int>(std::max(0L, now - ended));
}

std::string durationText(int minutes)
{
   const int held = std::max(0, minutes);
   char text[32];
   std::snprintf(text, sizeof(text), "%02d:%02d", held / 60, held % 60);
   return std::string(text);
}

std::vector<SheetWeek> sheetOf(const std::vector<Entry> &entries, const std::vector<std::string> &tags)
{
   std::map<std::string, SheetDay> days;
   // The entries of one day come one after another, so the day of the entry before is most often
   // the day of this one too.
   SheetDay *current = nullptr;
   for (const auto &entry : entries)
   {
      if (current == nullptr || current->date != entry.date)
      {
         current = &days[entry.date];
         current->date = entry.date;
      }
      current->minutes += entry.minutes;

      SheetEntry row;
      row.line = entry.line;
      row.minutes = entry.minutes;
      splitEntry(entry.text, tags, &row.tag, &row.description);
      current->entries.push_back(std::move(row));
   }

   std::map<std::string, SheetWeek> weeks;
   for (auto &pair : days)
   {
      SheetDay &day = pair.second;
      int year = 0, month = 0, number = 0;
      splitDate(day.date, &year, &month, &number);
      day.label = shortMonthName(month) + " " + std::to_string(number) + ", " + std::to_string(year);

      std::string first;
      std::string last;
      periodOf(day.date, Period::Week, &first, &last);

      SheetWeek &week = weeks[first];
      week.first = first;
      week.last = last;
      week.minutes += day.minutes;
      week.days.push_back(std::move(day));
   }

   std::vector<SheetWeek> found;
   for (auto &pair : weeks)
   {
      SheetWeek &week = pair.second;
      week.title = "Week " + std::to_string(weekNumber(week.first)) + " - " + longDayLabel(week.first) + " to " + longDayLabel(week.last);
      std::reverse(week.days.begin(), week.days.end());
      found.push_back(std::move(week));
   }
   std::reverse(found.begin(), found.end());
   return found;
}

}  // namespace timelog
