// Reading iCalendar (.ics) files and listing the events that fall in a span of time.
//
// Only the parts of RFC 5545 that a personal calendar export uses are read: VEVENT with DTSTART,
// DTEND or DURATION, SUMMARY, LOCATION, STATUS, RRULE, EXDATE and RECURRENCE-ID. A time with a
// TZID is read as local wall-clock time, which is right whenever the event was made in the time
// zone this machine is in. A time that ends in Z is UTC and is moved to local time.

#pragma once

#include <ctime>
#include <set>
#include <string>
#include <vector>

namespace timelog
{

struct CalendarEvent
{
   std::string uid;
   std::string summary;
   std::string location;
   std::time_t start = 0;
   std::time_t finish = 0;
   // True where DTSTART is a date with no time. Such an event covers whole days.
   bool allDay = false;
   // The RRULE text as written, and empty for an event that happens once.
   std::string rule;
   // The start times that EXDATE takes out of the rule.
   std::set<std::time_t> exceptions;
   // Where the event stands in for one occurrence of a recurring event with the same UID, the
   // start time of that occurrence. Zero otherwise.
   std::time_t replaces = 0;
};

struct Occurrence
{
   std::string summary;
   std::string location;
   std::time_t start = 0;
   std::time_t finish = 0;
   bool allDay = false;
   // Which of the calendar files the occurrence came from, counting from zero.
   int source = 0;
};

std::vector<CalendarEvent> parseCalendar(const std::string &text);

// The events in the file, and nothing where it cannot be read.
std::vector<CalendarEvent> readCalendar(const std::string &path);

// Every occurrence of the events that overlaps the span from "from" up to "to", sorted by start
// time and, for the same start, longest first. An event that takes no time is in the span when
// its start is.
std::vector<Occurrence> occurrences(const std::vector<CalendarEvent> &events, std::time_t from, std::time_t to);

// Local midnight at the start of the day "days" days after the day t falls in.
std::time_t midnight(std::time_t t, int days);

// The first word of an event title, in lower case. The word ends at a colon or a space, so
// "Office: standup" and "office standup" both give "office".
std::string firstWord(const std::string &title);

}  // namespace timelog
