// Where the time went over a period.
//
// The nesting is the chain of an entry rather than anything the configuration says, so work
// nobody listed still shows. The first piece of a chain is the group and the last piece before
// the description is the row under it, which is the same rule the chart names its series by.

#pragma once

#include <string>
#include <vector>

#include "timelog/log.hpp"

namespace timelog
{

struct BreakdownRow
{
   // The last piece of a chain before the description, or the whole of a chain that has only one
   // piece of its own.
   std::string name;
   int minutes = 0;
   // What it came to out of the whole of the period, which is every minute of every day of it.
   double share = 0;
};

struct BreakdownGroup
{
   // The first piece of a chain, before the first colon.
   std::string name;
   int minutes = 0;
   double share = 0;
   // The rows under it, longest first.
   std::vector<BreakdownRow> rows;
};

struct Breakdown
{
   std::string first;
   std::string last;
   int days = 0;
   // Minutes the log accounts for, and the minutes of the period it does not.
   int minutes = 0;
   int unlogged = 0;
   double unloggedShare = 0;
   // Longest first.
   std::vector<BreakdownGroup> groups;
};

Breakdown breakdownOf(const std::vector<Entry> &entries, const std::string &first, const std::string &last);

}  // namespace timelog
