#include "timelog/log.hpp"

#include "timelog/civil.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace timelog
{

namespace
{

// The number written in the count digits from where, which are known to be digits.
int numberAt(const std::string &text, size_t where, size_t count)
{
   int held = 0;
   for (size_t at = where; at < where + count; ++at) held = held * 10 + (text[at] - '0');
   return held;
}

// A line of the log is a stamp in this shape, where 9 stands for a digit and + for a sign, and
// then the entry, which holds no carriage return.
bool isStamped(const std::string &text)
{
   static const std::string shape = "9999-99-99 99:99 +9999: ";
   if (text.size() < shape.size()) return false;

   for (size_t at = 0; at < shape.size(); ++at)
   {
      const char held = text[at];
      if (shape[at] == '9' && (held < '0' || held > '9')) return false;
      if (shape[at] == '+' && held != '+' && held != '-') return false;
      if (shape[at] != '9' && shape[at] != '+' && held != shape[at]) return false;
   }

   return text.find('\r', shape.size()) == std::string::npos;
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
   const size_t at = prefix.size();
   return text.size() > at + 2 && text.compare(0, at, prefix) == 0 && text[at] == ':' && text[at + 1] == ' ';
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

   // Case is ignored unless what was typed holds a capital, the way a search in an editor or in
   // ripgrep with smart case works.
   const bool caseMatters = std::any_of(typed.begin(), typed.end(), [](char one) { return std::isupper(static_cast<unsigned char>(one)); });
   const auto fold = [caseMatters](std::string text)
   {
      if (!caseMatters)
         for (auto &one : text) one = static_cast<char>(std::tolower(static_cast<unsigned char>(one)));
      return text;
   };
   const std::string sought = fold(typed);

   std::vector<std::string> opens;
   std::vector<std::string> holds;
   std::vector<std::string> scattered;
   for (const auto &one : choices)
   {
      const std::string folded = fold(one);
      const size_t at = folded.find(sought);
      if (at == 0)
         opens.push_back(one);
      else if (at != std::string::npos)
         holds.push_back(one);
      else
      {
         // The letters typed, in order, with anything between them, so "offadm" finds
         // "office: admin".
         size_t from = 0;
         bool found = true;
         for (const char letter : sought)
         {
            from = folded.find(letter, from);
            if (from == std::string::npos)
            {
               found = false;
               break;
            }
            from += 1;
         }
         if (found) scattered.push_back(one);
      }
   }

   opens.insert(opens.end(), holds.begin(), holds.end());
   opens.insert(opens.end(), scattered.begin(), scattered.end());
   return opens;
}

bool chainBefore(const std::string &first, const std::string &second)
{
   const auto lowerBefore = [](char one, char other)
   { return std::tolower(static_cast<unsigned char>(one)) < std::tolower(static_cast<unsigned char>(other)); };

   size_t fromFirst = 0;
   size_t fromSecond = 0;
   for (;;)
   {
      const size_t endFirst = std::min(first.find(": ", fromFirst), first.size());
      const size_t endSecond = std::min(second.find(": ", fromSecond), second.size());
      const auto pieceFirst = first.begin() + static_cast<std::ptrdiff_t>(fromFirst);
      const auto pieceFirstEnd = first.begin() + static_cast<std::ptrdiff_t>(endFirst);
      const auto pieceSecond = second.begin() + static_cast<std::ptrdiff_t>(fromSecond);
      const auto pieceSecondEnd = second.begin() + static_cast<std::ptrdiff_t>(endSecond);

      if (std::lexicographical_compare(pieceFirst, pieceFirstEnd, pieceSecond, pieceSecondEnd, lowerBefore)) return true;
      if (std::lexicographical_compare(pieceSecond, pieceSecondEnd, pieceFirst, pieceFirstEnd, lowerBefore)) return false;

      // The pieces read the same. A chain that ends here holds the other, so it goes first, and two
      // that end together differ only in case, which the plain order settles.
      const bool firstEnds = endFirst == first.size();
      const bool secondEnds = endSecond == second.size();
      if (firstEnds && secondEnds) return first < second;
      if (firstEnds || secondEnds) return firstEnds;
      fromFirst = endFirst + 2;
      fromSecond = endSecond + 2;
   }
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

   while (std::getline(stream, text))
   {
      line += 1;
      if (!text.empty() && text.back() == '\r') text.pop_back();
      if (!isStamped(text)) continue;

      const std::string date = text.substr(0, 10);
      const std::string said = trimmed(text.substr(24));

      const int wall = numberAt(text, 11, 2) * 60 + numberAt(text, 14, 2);
      const int offset = (text[17] == '-' ? -1 : 1) * (numberAt(text, 18, 2) * 60 + numberAt(text, 20, 2));

      const long absolute = daysFromCivil(numberAt(text, 0, 4), numberAt(text, 5, 2), numberAt(text, 8, 2)) * 1440L + wall - offset;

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
