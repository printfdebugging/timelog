#include "timelog/log.hpp"

#include "timelog/civil.hpp"

#include <cstdio>
#include <fstream>
#include <regex>
#include <sstream>

namespace timelog
{

namespace
{

// A line of the log: the stamp that closed an entry, then the entry.
const std::regex &stampPattern()
{
   static const std::regex held(R"(^(\d{4})-(\d{2})-(\d{2}) (\d{2}):(\d{2}) ([-+]\d{4}): (.*)$)");
   return held;
}

std::string trimmed(const std::string &text)
{
   const auto first = text.find_first_not_of(" \t\r\n");
   if (first == std::string::npos) return std::string();
   const auto last = text.find_last_not_of(" \t\r\n");
   return text.substr(first, last - first + 1);
}

}  // namespace

bool matches(const std::string &text, const std::string &prefix)
{
   if (text == prefix) return true;
   const std::string head = prefix + ": ";
   return text.size() > head.size() && text.compare(0, head.size(), head) == 0;
}

bool matchesAny(const std::string &text, const std::vector<std::string> &prefixes)
{
   for (const auto &prefix : prefixes)
      if (matches(text, prefix)) return true;
   return false;
}

int endedAt(const Entry &entry)
{
   const int at = entry.start + entry.minutes;
   if (at > 0 && at % 1440 == 0) return 1440;
   return at % 1440;
}

std::string spanText(int minutes)
{
   char held[32];
   if (minutes >= 60)
      std::snprintf(held, sizeof(held), "%dh:%02dm", minutes / 60, minutes % 60);
   else
      std::snprintf(held, sizeof(held), "%dm", minutes);
   return std::string(held);
}

std::string clockText(int minute)
{
   if (minute >= 1440) return std::string("24:00");
   char held[16];
   std::snprintf(held, sizeof(held), "%02d:%02d", minute / 60, minute % 60);
   return std::string(held);
}

std::vector<std::string> matching(const std::vector<std::string> &choices, const std::string &typed)
{
   if (typed.empty()) return choices;

   std::vector<std::string> opens;
   std::vector<std::string> holds;
   for (const auto &one : choices)
   {
      const size_t at = one.find(typed);
      if (at == std::string::npos) continue;
      if (at == 0)
         opens.push_back(one);
      else
         holds.push_back(one);
   }

   opens.insert(opens.end(), holds.begin(), holds.end());
   return opens;
}

std::string categoryOf(const std::string &text)
{
   const auto at = text.find(": ");
   if (at == std::string::npos) return text;
   return text.substr(0, at);
}

std::vector<Entry> parseEntries(const std::string &contents)
{
   std::vector<Entry> found;
   std::istringstream stream(contents);
   std::string text;
   int line = 0;

   bool have = false;
   long previousAbsolute = 0;
   int previousWall = 0;
   std::string previousDate;

   std::smatch pieces;
   while (std::getline(stream, text))
   {
      line += 1;
      if (!text.empty() && text.back() == '\r') text.pop_back();
      if (!std::regex_match(text, pieces, stampPattern())) continue;

      const std::string date = pieces[1].str() + "-" + pieces[2].str() + "-" + pieces[3].str();
      const int hour = std::stoi(pieces[4].str());
      const int minute = std::stoi(pieces[5].str());
      const std::string zone = pieces[6].str();
      const std::string said = trimmed(pieces[7].str());

      const int wall = hour * 60 + minute;
      const int offset = (zone[0] == '-' ? -1 : 1) * (std::stoi(zone.substr(1, 2)) * 60 + std::stoi(zone.substr(3, 2)));

      int year = 0, month = 0, day = 0;
      splitDate(date, &year, &month, &day);
      const long absolute = daysFromCivil(year, month, day) * 1440L + wall - offset;

      if (have && said.find("***") == std::string::npos)
      {
         const long spent = absolute - previousAbsolute;
         const int opened = previousWall;
         // A day runs from midnight to midnight, so an entry that ran through one is two entries:
         // the evening belongs to the day it began on and the morning to the day it ended on.
         const long over = opened + spent - 1440;

         if (spent > 0)
         {
            const bool slack = said.find("**") != std::string::npos;
            if (over > 0)
            {
               Entry evening;
               evening.line = line;
               evening.date = previousDate;
               evening.start = opened;
               evening.minutes = 1440 - opened;
               evening.text = said;
               evening.slack = slack;
               found.push_back(evening);

               Entry morning;
               morning.line = line;
               morning.date = date;
               morning.start = 0;
               morning.minutes = static_cast<int>(over);
               morning.text = said;
               morning.slack = slack;
               found.push_back(morning);
            }
            else
            {
               // An entry that ended exactly at midnight is the last of the day it ran in rather
               // than the first of the next, so it takes the day the line above it was stamped on.
               // For every other entry that day and the day of its own stamp are the same.
               Entry one;
               one.line = line;
               one.date = previousDate;
               one.start = opened;
               one.minutes = static_cast<int>(spent);
               one.text = said;
               one.slack = slack;
               found.push_back(one);
            }
         }
      }

      have = true;
      previousAbsolute = absolute;
      previousWall = wall;
      previousDate = date;
   }

   return found;
}

std::vector<Entry> readEntries(const std::string &path)
{
   std::ifstream file(path);
   if (!file) return std::vector<Entry>();
   std::ostringstream held;
   held << file.rdbuf();
   return parseEntries(held.str());
}

}  // namespace timelog
