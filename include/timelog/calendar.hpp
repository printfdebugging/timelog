// The month and the year, both derived from the same entries as the day.

#pragma once

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"

namespace timelog
{

enum class HourCell
{
   // Nothing was written over that hour.
   Blank,
   // The hour went to a box.
   Good,
   // The hour went to nothing the day asked for.
   Bad
};

struct MonthDay
{
   std::string date;
   // The day of the month, and the first two letters of its weekday name.
   int day = 0;
   std::string weekday;
   std::array<HourCell, 24> hours {};
};

struct MonthTotal
{
   std::string label;
   int done = 0;
   int wants = 0;
};

struct MonthGrid
{
   int year = 0;
   int month = 0;
   std::string name;
   std::vector<MonthDay> days;
   std::vector<MonthTotal> totals;
};

// The entries of the log grouped by the day they belong to.
std::map<std::string, std::vector<Entry>> byDate(const std::vector<Entry> &entries);

// The twenty-four hours of a day, each judged by the entry that covered most of it.
std::array<HourCell, 24> hoursOfDay(const Config &config, const std::vector<Entry> &entries);

// The month the date falls in, up to and including today, with one line per box saying what it had
// against what it owed over those days.
MonthGrid monthOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today);

// How much of what a day asked for happened, as a fraction of one. Nothing at all where nothing
// was logged, which is a day with nothing to say rather than a day that went badly.
std::optional<double> scoreOfDay(const Config &config, const std::vector<Entry> &entries);

struct YearDay
{
   std::string date;
   int day = 0;
   // Nothing where the day has no entries, and where the day is still to come.
   std::optional<double> share;
};

struct YearMonth
{
   int month = 0;
   std::string name;
   std::vector<YearDay> days;
};

struct YearGrid
{
   int year = 0;
   std::vector<YearMonth> months;
};

// The year the date falls in as twelve rows of days. Days after today are left out.
YearGrid yearOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today);

}  // namespace timelog
