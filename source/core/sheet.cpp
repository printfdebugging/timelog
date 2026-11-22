#include "timelog/sheet.hpp"

#include "timelog/civil.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <numeric>
#include <string_view>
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
   // The place of the part in the parts of the row, made where the row has none of that name.
   const auto partOf = [&mondays](TagWeeks &row, std::string_view name)
   {
      const auto held = std::find_if(row.parts.begin(), row.parts.end(), [&name](const TagWeeks &one)
                                     { return one.name == name; });
      if (held != row.parts.end()) return static_cast<size_t>(held - row.parts.begin());
      row.parts.push_back(TagWeeks { std::string(name), std::vector<int>(mondays.size(), 0), std::vector<int>(mondays.size(), 0), {} });
      return row.parts.size() - 1;
   };
   // How many different lines of log.txt are held.
   const auto distinct = [](std::vector<int> &lines)
   {
      std::sort(lines.begin(), lines.end());
      return static_cast<int>(std::unique(lines.begin(), lines.end()) - lines.begin());
   };

   for (const auto &tag : tags)
   {
      const std::string category = categoryOf(tag);
      if (rowOf(category) == found.end()) found.push_back(TagWeeks { category, std::vector<int>(mondays.size(), 0), std::vector<int>(mondays.size(), 0), {} });
   }

   for (const auto &week : weeks)
   {
      const auto column = std::find(mondays.begin(), mondays.end(), week.first);
      if (column == mondays.end()) continue;
      const auto at = static_cast<size_t>(column - mondays.begin());

      // The lines of log.txt each row and each of its parts took entries from, so the two halves
      // of an entry that ran through midnight are one entry. The lines of a part stand at the
      // place the part has in its row.
      std::vector<std::vector<int>> lines(found.size());
      std::vector<std::vector<std::vector<int>>> partLines(found.size());
      for (const auto &day : week.days)
      {
         for (const auto &entry : day.entries)
         {
            const std::string category = categoryOf(entry.tag.empty() ? entry.description : entry.tag);
            const auto row = rowOf(category);
            if (row == found.end()) continue;
            const auto index = static_cast<size_t>(row - found.begin());
            row->minutes[at] += entry.minutes;
            lines[index].push_back(entry.line);

            const std::string_view chain = entry.tag.empty() ? std::string_view(category) : std::string_view(entry.tag);
            const auto last = chain.rfind(": ");
            const size_t part = partOf(*row, last == std::string_view::npos ? chain : chain.substr(last + 2));
            row->parts[part].minutes[at] += entry.minutes;
            if (partLines[index].size() <= part) partLines[index].resize(part + 1);
            partLines[index][part].push_back(entry.line);
         }
      }
      for (size_t row = 0; row < found.size(); ++row)
      {
         found[row].entries[at] = distinct(lines[row]);
         for (size_t part = 0; part < partLines[row].size(); ++part) found[row].parts[part].entries[at] = distinct(partLines[row][part]);
      }
   }

   for (auto &row : found)
   {
      std::vector<std::pair<int, TagWeeks>> totalled;
      for (auto &part : row.parts) totalled.emplace_back(std::accumulate(part.minutes.begin(), part.minutes.end(), 0), std::move(part));
      std::sort(totalled.begin(), totalled.end(), [](const auto &one, const auto &other)
                { return one.first != other.first ? one.first > other.first : one.second.name < other.second.name; });
      row.parts.clear();
      for (auto &one : totalled) row.parts.push_back(std::move(one.second));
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
