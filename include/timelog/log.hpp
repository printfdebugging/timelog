// Reading log.txt, which is the only record.
//
// A line is a stamp, a colon and a space, then the entry. The stamp says when the entry ended, so
// an entry runs from the stamp on the line above it to its own and the first line of the file
// measures nothing.

#pragma once

#include <string>
#include <vector>

namespace timelog
{

struct Entry
{
   // The line of log.txt the entry was read from, counting from one. Both halves of an entry that
   // ran through midnight carry the line the whole of it was written on.
   int line = 0;
   // The day the entry belongs to, as YYYY-MM-DD.
   std::string date;
   // The minute of the day it began at, from zero to 1439.
   int start = 0;
   int minutes = 0;
   std::string text;
   // True where the text holds a double asterisk, which is time that was counted and marked.
   bool slack = false;
};

// Every entry of the log, oldest first. An entry whose text holds a triple asterisk is left out
// altogether, and one that ran through midnight is two entries: the evening part belongs to the
// day it began on and the morning part to the day it ended on.
std::vector<Entry> readEntries(const std::string &path);

// The same, from text already in hand.
std::vector<Entry> parseEntries(const std::string &contents);

// Whether the text is one of the prefixes or sits under one of them. A prefix matches a whole
// piece, so office matches "office: cool" and never "officework". Every total, every mark and
// every chart rests on this one rule.
bool matches(const std::string &text, const std::string &prefix);
bool matchesAny(const std::string &text, const std::vector<std::string> &prefixes);

// The minute of the day the entry was stamped at. An entry that ran up to midnight closed at the
// end of its day rather than at the start of the next, so it reads as 1440 rather than as zero.
int endedAt(const Entry &entry);

// The choices that hold the letters typed in the order they were typed, with anything between
// them, so "offadm" finds "office: admin". The ones that open with what was typed come first,
// then the ones that hold it unbroken, then the rest, and within each the order they came in.
// Case is ignored unless what was typed holds a capital.
std::vector<std::string> matching(const std::vector<std::string> &choices, const std::string &typed);

// Whether one chain goes before another in a list of chains. They are compared a piece at a time,
// ignoring case, so a tag comes straight before the chains under it: "admin", then "admin: mail",
// then "admin: mail: inbox", then "admin: review", and only then "admin-old" or "audit".
bool chainBefore(const std::string &first, const std::string &second);

// The first piece of a chain, which is the category the entry was filed under.
std::string categoryOf(const std::string &text);

// "1h:20m" and "45m", never "1h20m".
std::string spanText(int minutes);

// "09:30", and "24:00" for midnight at the end of a day.
std::string clockText(int minute);

}  // namespace timelog
