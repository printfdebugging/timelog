// The month, derived from the same entries as the day.

#pragma once

#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"

namespace timelog
{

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
   // The days of the month counted so far, which is what each box is asked for that many times
   // over.
   int days = 0;
   std::vector<MonthTotal> totals;
};

// The month the date falls in, up to and including today, with one line per box saying what it had
// against what it owed over those days.
MonthGrid monthOf(const Config &config, const std::vector<Entry> &entries, const std::string &date, const std::string &today);

}  // namespace timelog
