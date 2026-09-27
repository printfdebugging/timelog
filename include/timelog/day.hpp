// A day as a run of boxes.
//
// A box has a size and a place in the order and no hour of its own. The first box is the anchor,
// which is sleep, and everything else follows it, so a day that starts late is a day that runs
// late rather than one that failed.

#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/tasks.hpp"

namespace timelog
{

enum class BoxStatus
{
   // Nothing matching the box has been logged on the day.
   NotStarted,
   // Some of the box's time has been logged and not all of it.
   Running,
   // The box has had the time it asks for.
   Done
};

struct BoxState
{
   int index = 0;
   std::string label;
   int logged = 0;
   int wants = 0;
   BoxStatus status = BoxStatus::NotStarted;
   std::vector<Entry> lines;
};

struct DayState
{
   std::vector<BoxState> boxes;
   // The box that has been started and not yet had its time, where there is one.
   std::optional<int> running;
   // The box that may be started now, which is the first with time still owed.
   std::optional<int> next;
   std::vector<Entry> loose;
   int logged = 0;
   int owed = 0;
};

// Whether the box holds on that day. A box that names no days holds on every one of them.
bool boxOnDay(const Box &box, const std::string &date);

// The minutes a box is asked for across a stretch of days, counting only the days it holds on. A
// box of eight hours on weekdays is asked for eight hours twenty-two times over a month with
// twenty-two weekdays in it, and not thirty.
int askedOver(const Box &box, const std::string &first, const std::string &last);

DayState readDay(const Config &config, const std::vector<Entry> &entries, const std::string &date);

// How each entry of the day was judged, keyed by the line it was read from. True where the box in
// hand asked for it and false where a box that has not come round yet did. An entry no box asks
// for and one the day counts as natural are both left out, so a line with no verdict was not
// judged either way.
std::map<int, bool> judge(const Config &config, const std::vector<Entry> &entries, const std::string &date);

enum class Verdict
{
   // Nothing judged the entry either way.
   None,
   // The box in hand asked for the entry.
   Good,
   // The entry belonged to a box that had not come round yet.
   Bad
};

// One line of the day view. A box names itself the first time one of its entries is reached and a
// bracket runs from that line down through the entries under it.
struct TimelineRow
{
   enum class Kind
   {
      Box,
      LogEntry
   };

   // Where the bracket down the left edge stands on this line.
   enum class Edge
   {
      // The line is outside every bracket.
      None,
      // The bracket is open above and below this line.
      Open,
      // The bracket ends on this line.
      Close
   };

   Kind kind = Kind::LogEntry;

   // Filled on a box line.
   int boxIndex = 0;
   std::string label;
   int logged = 0;
   int wants = 0;
   BoxStatus status = BoxStatus::NotStarted;
   // True where the box has entries under it, which is what opens its bracket.
   bool opens = false;
   // True where the box is the one holding the day right now.
   bool current = false;

   // Filled on an entry line.
   int line = 0;
   std::string text;
   // The minute the entry was stamped at, where 1440 is midnight at the end of the day.
   int endMinute = 0;
   int minutes = 0;
   bool slack = false;
   Verdict verdict = Verdict::None;
   Edge edge = Edge::None;
};

std::vector<TimelineRow> timeline(const Config &config, const std::vector<Entry> &entries, const std::string &date);

// One piece of what is still to come.
struct AheadRow
{
   // The minute of the day the piece begins at, which may run past 1440 on a day that runs late.
   int at = 0;
   std::string label;
   int minutes = 0;
   // True where the row is something that happens at an hour of its own rather than a box.
   bool pinned = false;
};

// Everything that happens at an hour of its own on the date, earliest first.
std::vector<AheadRow> pinsOfDay(const std::vector<Task> &tasks, const std::string &date);

// What is left of the day: every box with time still owed laid end to end from now, in order, with
// a pin splitting the box it falls inside.
std::vector<AheadRow> ahead(const Config &config, const std::vector<Entry> &entries, const std::vector<Task> &tasks, const std::string &date, int now);

}  // namespace timelog
