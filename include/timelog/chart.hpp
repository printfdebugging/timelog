// Time spent per day over a period, as the series a chart draws.
//
// An entry is named by its chain with the description dropped, then by the first and the last of
// what is left: "office: cool: fixed the tile cache" is office and cool, and
// "office: cool: 1234: fix the crash" is office and 1234. The pieces between the two read the same
// on every entry of an area, so the pair is what tells one entry from another.

#pragma once

#include <string>
#include <vector>

#include "timelog/log.hpp"

namespace timelog
{

enum class Depth
{
   // One series per area, which is the first piece of a chain.
   Area,
   // One series per task, which is the first piece and the last together.
   Task
};

struct ChartSeries
{
   // What the legend and the tooltip call it, which is the key at the depth in hand.
   std::string name;
   int minutes = 0;
   // The place the series takes when the whole period is ordered longest first, which is what
   // picks its colour. It is worked out with nothing hidden, so what is left on the chart keeps
   // the colour it had.
   int colour = 0;
   // Minutes on each day of the period, one entry per day, zero on a day nothing was logged.
   std::vector<int> perDay;
};

// One task of the legend tree, which is the smallest thing a box can turn off.
struct ChartLeaf
{
   std::string key;
   std::string name;
   int minutes = 0;
   // The colour the row draws its swatch in, and -1 on a row the depth in hand gives no series of
   // its own.
   int colour = -1;
};

struct ChartGroup
{
   std::string name;
   int minutes = 0;
   int colour = -1;
   std::vector<ChartLeaf> leaves;
};

struct ChartData
{
   // Every day of the period in order, so a day nothing was logged on still takes its place.
   std::vector<std::string> days;
   // The series that are shown, longest first.
   std::vector<ChartSeries> series;
   // Everything the period holds whether its box is ticked or not, longest first, so the boxes
   // keep their places as they are turned on and off.
   std::vector<ChartGroup> tree;
   // Minutes over the series that are shown.
   int minutes = 0;
   // The busiest day's total over the series that are shown, which is what a stacked shape is
   // drawn to.
   int dayHigh = 0;
   // The most one series had on one day, which is what a shape that draws each series from the
   // axis in its own right is drawn to.
   int seriesHigh = 0;
};

// The pieces that name an entry: the description dropped, then the first and the last of what is
// left.
std::vector<std::string> chainOf(const std::string &text);

// A chain written as one string, which is the key a legend box and the hidden list use.
std::string chainKey(const std::vector<std::string> &chain);

// The series of a period. Hidden holds task keys, which is what one box of the legend turns off.
ChartData chartOf(const std::vector<Entry> &entries, const std::string &first, const std::string &last, Depth depth, bool countSlack, const std::vector<std::string> &hidden);

// "25 Sep", which is what a day is called on the axis and in the tooltip.
std::string dayLabel(const std::string &date);

}  // namespace timelog
