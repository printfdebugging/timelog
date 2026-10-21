#include "timelog/calendar.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>

namespace timelog
{

namespace
{

// The weekday numbers that std::tm uses, where Sunday is 0.
int weekdayIndex(const std::string &name)
{
   static const char *names[] = { "SU", "MO", "TU", "WE", "TH", "FR", "SA" };
   for (int at = 0; at < 7; ++at)
      if (name == names[at]) return at;
   return -1;
}

std::tm localOf(std::time_t t)
{
   std::tm held {};
#if defined(_WIN32)
   localtime_s(&held, &t);
#else
   localtime_r(&t, &held);
#endif
   return held;
}

// The moment a local wall-clock time stands for. The fields may run past their range, so day 32
// of a month is the first of the next, and the daylight saving flag is left for the library to
// work out.
std::time_t localTime(int year, int month, int day, int hour = 0, int minute = 0, int second = 0)
{
   std::tm held {};
   held.tm_year = year - 1900;
   held.tm_mon = month - 1;
   held.tm_mday = day;
   held.tm_hour = hour;
   held.tm_min = minute;
   held.tm_sec = second;
   held.tm_isdst = -1;
   return std::mktime(&held);
}

// How far the local clock is ahead of UTC at the moment t, in seconds.
long utcOffset(std::time_t t)
{
   std::tm there {};
#if defined(_WIN32)
   gmtime_s(&there, &t);
#else
   gmtime_r(&t, &there);
#endif
   there.tm_isdst = localOf(t).tm_isdst;
   return static_cast<long>(std::difftime(t, std::mktime(&there)));
}

struct Moment
{
   std::time_t at = 0;
   bool dateOnly = false;
};

int number(const std::string &text, size_t from, size_t length)
{
   return std::stoi(text.substr(from, length));
}

bool allDigits(const std::string &text, size_t from, size_t length)
{
   if (text.size() < from + length) return false;
   for (size_t at = from; at < from + length; ++at)
      if (!std::isdigit(static_cast<unsigned char>(text[at]))) return false;
   return true;
}

// A DATE value such as 20261021, or a DATE-TIME value such as 20261021T090000 or 20261021T090000Z.
std::optional<Moment> parseMoment(const std::string &value)
{
   if (!allDigits(value, 0, 8)) return std::nullopt;
   const int year = number(value, 0, 4);
   const int month = number(value, 4, 2);
   const int day = number(value, 6, 2);
   if (value.size() == 8) return Moment { localTime(year, month, day), true };

   if (value.size() < 15 || value[8] != 'T' || !allDigits(value, 9, 6)) return std::nullopt;
   std::time_t at = localTime(year, month, day, number(value, 9, 2), number(value, 11, 2), number(value, 13, 2));
   // mktime reads the fields as local time. A value that ends in Z is UTC, so it is moved by the
   // distance between the two clocks.
   if (value.size() > 15 && value[15] == 'Z') at += utcOffset(at);
   return Moment { at, false };
}

// A DURATION value such as PT1H30M or P2D, in seconds.
long parseDuration(const std::string &value)
{
   long seconds = 0;
   long amount = 0;
   for (const char one : value)
   {
      if (std::isdigit(static_cast<unsigned char>(one)))
      {
         amount = amount * 10 + (one - '0');
         continue;
      }
      switch (one)
      {
         case 'W': seconds += amount * 604800; break;
         case 'D': seconds += amount * 86400; break;
         case 'H': seconds += amount * 3600; break;
         case 'M': seconds += amount * 60; break;
         case 'S': seconds += amount; break;
         default: break;
      }
      amount = 0;
   }
   return !value.empty() && value.front() == '-' ? -seconds : seconds;
}

std::string unescape(const std::string &value)
{
   std::string held;
   for (size_t at = 0; at < value.size(); ++at)
   {
      if (value[at] == '\\' && at + 1 < value.size())
      {
         const char next = value[++at];
         held += (next == 'n' || next == 'N') ? '\n' : next;
         continue;
      }
      held += value[at];
   }
   return held;
}

std::string upper(std::string text)
{
   for (auto &one : text) one = static_cast<char>(std::toupper(static_cast<unsigned char>(one)));
   return text;
}

struct Rule
{
   std::string frequency;
   int interval = 1;
   int count = 0;
   std::optional<std::time_t> until;
   // Each BYDAY entry as a weekday and a position in the month, where 0 means every one, 2 the
   // second and -1 the last.
   std::vector<std::pair<int, int>> days;
   std::vector<int> monthDays;
};

Rule parseRule(const std::string &text)
{
   Rule rule;
   std::istringstream parts(text);
   std::string part;
   while (std::getline(parts, part, ';'))
   {
      const auto equals = part.find('=');
      if (equals == std::string::npos) continue;
      const std::string key = upper(part.substr(0, equals));
      const std::string value = part.substr(equals + 1);
      if (key == "FREQ")
         rule.frequency = upper(value);
      else if (key == "INTERVAL")
         rule.interval = std::max(1, std::atoi(value.c_str()));
      else if (key == "COUNT")
         rule.count = std::atoi(value.c_str());
      else if (key == "UNTIL")
      {
         if (const auto moment = parseMoment(value)) rule.until = moment->at;
      }
      else if (key == "BYDAY" || key == "BYMONTHDAY")
      {
         std::istringstream items(value);
         std::string item;
         while (std::getline(items, item, ','))
         {
            if (item.empty()) continue;
            if (key == "BYMONTHDAY")
            {
               rule.monthDays.push_back(std::atoi(item.c_str()));
               continue;
            }
            if (item.size() < 2) continue;
            const int weekday = weekdayIndex(upper(item.substr(item.size() - 2)));
            const std::string position = item.substr(0, item.size() - 2);
            if (weekday >= 0) rule.days.emplace_back(weekday, position.empty() ? 0 : std::atoi(position.c_str()));
         }
      }
   }
   return rule;
}

int daysInMonth(int year, int month)
{
   return localOf(localTime(year, month + 1, 0, 12)).tm_mday;
}

struct Date
{
   int year;
   int month;
   int day;
};

// The days of one month that a BYDAY entry picks. Position 2 is the second of those weekdays in
// the month, -1 the last, and 0 every one.
std::vector<int> monthWeekdays(int year, int month, int weekday, int position)
{
   const int first = localOf(localTime(year, month, 1, 12)).tm_wday;
   const int length = daysInMonth(year, month);
   std::vector<int> days;
   for (int day = 1 + ((weekday - first) % 7 + 7) % 7; day <= length; day += 7) days.push_back(day);
   if (position == 0) return days;
   const int index = position > 0 ? position - 1 : static_cast<int>(days.size()) + position;
   if (index < 0 || index >= static_cast<int>(days.size())) return {};
   return { days[static_cast<size_t>(index)] };
}

// The dates that one period of a rule gives, in order. A day number may run past the end of its
// month, and mktime carries it into the next one. The period counts in steps of the rule's
// INTERVAL from the period that holds the first occurrence. A frequency this does not read gives
// nothing.
std::optional<std::vector<Date>> periodDates(const Rule &rule, const std::tm &base, int period)
{
   const int step = period * rule.interval;
   const int year = base.tm_year + 1900;
   const int month = base.tm_mon + 1;
   std::vector<Date> dates;

   if (rule.frequency == "DAILY")
   {
      dates.push_back({ year, month, base.tm_mday + step });
   }
   else if (rule.frequency == "WEEKLY")
   {
      if (rule.days.empty())
      {
         dates.push_back({ year, month, base.tm_mday + 7 * step });
      }
      else
      {
         // Weeks start on Monday, the RFC 5545 default.
         const int monday = base.tm_mday - (base.tm_wday + 6) % 7 + 7 * step;
         for (const auto &entry : rule.days) dates.push_back({ year, month, monday + (entry.first + 6) % 7 });
      }
   }
   else if (rule.frequency == "MONTHLY")
   {
      const std::tm first = localOf(localTime(year, month + step, 1, 12));
      const int shownYear = first.tm_year + 1900;
      const int shownMonth = first.tm_mon + 1;
      const int length = daysInMonth(shownYear, shownMonth);
      if (!rule.days.empty())
      {
         for (const auto &entry : rule.days)
            for (const int day : monthWeekdays(shownYear, shownMonth, entry.first, entry.second)) dates.push_back({ shownYear, shownMonth, day });
      }
      else if (!rule.monthDays.empty())
      {
         for (int day : rule.monthDays)
         {
            // A negative day counts back from the end of the month, so -1 is the last day.
            if (day < 0) day = length + 1 + day;
            if (day >= 1 && day <= length) dates.push_back({ shownYear, shownMonth, day });
         }
      }
      else if (base.tm_mday <= length)
      {
         // A month too short for the day is skipped, as RFC 5545 says.
         dates.push_back({ shownYear, shownMonth, base.tm_mday });
      }
   }
   else if (rule.frequency == "YEARLY")
   {
      if (base.tm_mday <= daysInMonth(year + step, month)) dates.push_back({ year + step, month, base.tm_mday });
   }
   else
   {
      return std::nullopt;
   }

   std::sort(dates.begin(), dates.end(), [](const Date &a, const Date &b) { return a.day < b.day; });
   return dates;
}

// A daily rule with a BYDAY list lets through only the weekdays it names.
bool weekdayAllowed(const Rule &rule, std::time_t t)
{
   if (rule.frequency != "DAILY" || rule.days.empty()) return true;
   const int weekday = localOf(t).tm_wday;
   for (const auto &entry : rule.days)
      if (entry.first == weekday) return true;
   return false;
}

bool overlaps(std::time_t start, std::time_t finish, std::time_t from, std::time_t to)
{
   if (start == finish) return start >= from && start < to;
   return start < to && finish > from;
}

// A recurring event is stepped through from its first occurrence, so COUNT counts from there.
// The walk stops at the end of the span, at UNTIL, at COUNT, or after a bounded number of
// periods.
void expand(const CalendarEvent &event, std::time_t from, std::time_t to, const std::set<std::time_t> &replaced, std::vector<Occurrence> &out)
{
   const auto add = [&](std::time_t start, std::time_t finish)
   {
      out.push_back({ event.summary, event.location, start, finish, event.allDay, 0 });
   };

   const std::time_t length = event.finish - event.start;
   if (event.rule.empty())
   {
      if (overlaps(event.start, event.finish, from, to)) add(event.start, event.finish);
      return;
   }

   const Rule rule = parseRule(event.rule);
   const std::tm base = localOf(event.start);
   int count = 0;

   for (int period = 0; period < 100000; ++period)
   {
      const auto dates = periodDates(rule, base, period);
      if (!dates) return;
      for (const auto &date : *dates)
      {
         // The hour comes from the first occurrence, so the event keeps its wall-clock time on
         // both sides of a daylight saving change.
         const std::time_t start = localTime(date.year, date.month, date.day, base.tm_hour, base.tm_min, base.tm_sec);
         if (start < event.start || !weekdayAllowed(rule, start)) continue;
         if (start >= to || (rule.until && start > *rule.until)) return;
         count += 1;
         if (rule.count > 0 && count > rule.count) return;
         const std::time_t finish = start + length;
         if (event.exceptions.count(start) == 0 && replaced.count(start) == 0 && overlaps(start, finish, from, to)) add(start, finish);
      }
   }
}

}  // namespace

std::vector<CalendarEvent> parseCalendar(const std::string &text)
{
   // A long line is folded onto the next by a line break and one space or tab.
   std::vector<std::string> lines;
   std::istringstream stream(text);
   std::string line;
   while (std::getline(stream, line))
   {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (!line.empty() && (line.front() == ' ' || line.front() == '\t') && !lines.empty())
         lines.back() += line.substr(1);
      else
         lines.push_back(line);
   }

   std::vector<CalendarEvent> events;
   std::optional<CalendarEvent> event;
   bool cancelled = false;
   int nested = 0;
   long duration = 0;
   bool hasDuration = false;
   bool hasFinish = false;

   for (const auto &one : lines)
   {
      const auto colon = one.find(':');
      if (colon == std::string::npos) continue;
      const std::string head = one.substr(0, colon);
      const std::string value = one.substr(colon + 1);
      const std::string name = upper(head.substr(0, head.find(';')));

      if (name == "BEGIN" && value == "VEVENT")
      {
         event = CalendarEvent();
         cancelled = hasDuration = hasFinish = false;
         nested = 0;
         duration = 0;
      }
      else if (!event)
      {
         continue;
      }
      else if (name == "BEGIN")
      {
         // An alarm inside an event has properties of its own, such as a SUMMARY, and those are
         // not the event's.
         nested += 1;
      }
      else if (name == "END" && value != "VEVENT")
      {
         nested -= 1;
      }
      else if (name == "END")
      {
         if (event->start != 0 && !cancelled)
         {
            if (!hasFinish)
            {
               if (hasDuration)
                  event->finish = event->start + duration;
               else if (event->allDay)
                  event->finish = midnight(event->start, 1);
               else
                  event->finish = event->start;
            }
            events.push_back(*event);
         }
         event.reset();
      }
      else if (nested == 0)
      {
         if (name == "SUMMARY")
            event->summary = unescape(value);
         else if (name == "LOCATION")
            event->location = unescape(value);
         else if (name == "UID")
            event->uid = value;
         else if (name == "STATUS")
            cancelled = upper(value) == "CANCELLED";
         else if (name == "RRULE")
            event->rule = value;
         else if (name == "DURATION")
         {
            duration = parseDuration(value);
            hasDuration = true;
         }
         else if (name == "DTSTART")
         {
            if (const auto moment = parseMoment(value))
            {
               event->start = moment->at;
               event->allDay = moment->dateOnly;
            }
         }
         else if (name == "DTEND")
         {
            if (const auto moment = parseMoment(value))
            {
               event->finish = moment->at;
               hasFinish = true;
            }
         }
         else if (name == "RECURRENCE-ID")
         {
            if (const auto moment = parseMoment(value)) event->replaces = moment->at;
         }
         else if (name == "EXDATE")
         {
            std::istringstream items(value);
            std::string item;
            while (std::getline(items, item, ','))
               if (const auto moment = parseMoment(item)) event->exceptions.insert(moment->at);
         }
      }
   }
   return events;
}

std::vector<CalendarEvent> readCalendar(const std::string &path)
{
   std::ifstream file(path);
   if (!file) return {};
   std::ostringstream text;
   text << file.rdbuf();
   return parseCalendar(text.str());
}

std::vector<Occurrence> occurrences(const std::vector<CalendarEvent> &events, std::time_t from, std::time_t to)
{
   // An event with a RECURRENCE-ID stands in for one occurrence of the recurring event with the
   // same UID.
   std::map<std::string, std::set<std::time_t>> replaced;
   for (const auto &event : events)
      if (event.replaces != 0 && !event.uid.empty()) replaced[event.uid].insert(event.replaces);

   static const std::set<std::time_t> none;
   std::vector<Occurrence> out;
   for (const auto &event : events)
   {
      const auto held = replaced.find(event.uid);
      const bool recurring = event.replaces == 0 && held != replaced.end();
      expand(event, from, to, recurring ? held->second : none, out);
   }

   std::stable_sort(out.begin(), out.end(), [](const Occurrence &a, const Occurrence &b)
                    {
      if (a.start != b.start) return a.start < b.start;
      return a.finish > b.finish; });
   return out;
}

std::time_t midnight(std::time_t t, int days)
{
   const std::tm held = localOf(t);
   return localTime(held.tm_year + 1900, held.tm_mon + 1, held.tm_mday + days);
}

std::string firstWord(const std::string &title)
{
   size_t from = 0;
   while (from < title.size() && std::isspace(static_cast<unsigned char>(title[from]))) from += 1;
   size_t to = from;
   while (to < title.size() && title[to] != ':' && !std::isspace(static_cast<unsigned char>(title[to]))) to += 1;
   std::string word = title.substr(from, to - from);
   for (auto &one : word) one = static_cast<char>(std::tolower(static_cast<unsigned char>(one)));
   return word;
}

}  // namespace timelog
