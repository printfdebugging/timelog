// The log as a timesheet: a week holds the days it covers and a day holds what was logged on it.
//
// Nothing here is stored. Every duration is the gap between two stamps of the log, so an entry
// that was edited keeps the stretch it measured and an entry that was removed hands its time to
// the one after it.

#pragma once

#include <string>
#include <vector>

#include "timelog/log.hpp"

namespace timelog
{

struct SheetEntry
{
   // The line of log.txt the entry was read from. An entry that ran through midnight is two rows
   // on two days, and both carry the line the whole of it was written on.
   int line = 0;
   // The tag the entry was filed under, which is the longest configured one the entry sits under,
   // and empty on an entry no configured tag covers.
   std::string tag;
   // What is left once the tag has been taken off, which is the whole of the entry where there is
   // no tag.
   std::string description;
   int minutes = 0;
};

struct SheetDay
{
   std::string date;
   // "Sep 26, 2026".
   std::string label;
   int minutes = 0;
   std::vector<SheetEntry> entries;
};

struct SheetWeek
{
   // The Monday and the Sunday of the week.
   std::string first;
   std::string last;
   // "Week 39 - September 21, 2026 to September 27, 2026".
   std::string title;
   int minutes = 0;
   // Newest first, and only the days something was logged on.
   std::vector<SheetDay> days;
};

// The whole log as weeks, newest first, and only the weeks something was logged in. Tags are the
// configured ones, longest match first, which is the same list the tag field completes against.
std::vector<SheetWeek> sheetOf(const std::vector<Entry> &entries, const std::vector<std::string> &tags);

struct TopTotal
{
   // The first piece of the chain, which is everything before the first colon and space.
   std::string name;
   int minutes = 0;
};

// What a run of days came to under each of the names it was logged under, longest first. Only the
// first piece of a chain counts, so "office: cool: tile cache" and "office: meeting" are both
// office, and the lines add up to the total of the days.
std::vector<TopTotal> topTotals(const std::vector<SheetDay> &days);

struct TagWeeks
{
   // A category of the configuration, such as "office".
   std::string name;
   // One value for each week asked about, in the same order. Every entry written under the
   // category counts, whichever chain of it the entry sits under. An entry that ran through
   // midnight counts once.
   std::vector<int> minutes;
   std::vector<int> entries;
   // The same weeks split by the last piece of the tag an entry was filed under, so
   // "admin: foo: bar: baz" counts under "baz". An entry no configured tag covers counts under the
   // name of the category itself. Only the pieces something was logged under in those weeks are
   // here, the largest total first, and each holds no parts of its own.
   std::vector<TagWeeks> parts;
};

// The Mondays of the weeks of the year, oldest first. A week belongs to the year its Thursday
// falls in, so the first Monday may be in the December before.
std::vector<std::string> weeksOfYear(int year);

// What each configured category came to in each of the weeks named by their Mondays, in the order
// the tags name the categories, with the parts of each.
std::vector<TagWeeks> tagWeeks(const std::vector<SheetWeek> &weeks, const std::vector<std::string> &tags, const std::vector<std::string> &mondays);

// The tag an entry sits under and what is left of it once that tag has been taken off.
void splitEntry(const std::string &text, const std::vector<std::string> &tags, std::string *tag, std::string *description);

// The minutes from the last stamp of the log to the moment given, which is what an entry saved at
// that moment would be worth. It is nothing where the log is empty, and nothing where the log
// already reaches past that moment.
int sinceLast(const std::vector<Entry> &entries, const std::string &date, int minute);

// "46:06", which is how a timesheet writes a length. It runs past twenty-four hours, since a week
// holds more than a day does.
std::string durationText(int minutes);

}  // namespace timelog
