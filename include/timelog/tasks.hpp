// Reading tasks.txt, which is what is meant to happen.
//
//     - [ ] office: cool | weekly meeting { every = "thu", at = "14:00" }
//     - [3] upkeep: care | water the plants { every = "everyday" }
//     - [x] 2026-09-26 11:07 upkeep: food | breakfast
//
// A box, a chain, a bar, the words, and an optional list of fields at the end. Ticking a one-off
// writes its entry to the log and stamps the line. A task that comes round is never crossed off:
// its box counts the times it has been kept.

#pragma once

#include <map>
#include <string>
#include <vector>

namespace timelog
{

struct Task
{
   int line = 0;
   std::string chain;
   std::string text;
   // The day and time a one-off was kept on, empty on one that has not been.
   std::string stamp;
   // The number of times a task that comes round has been kept, zero on one that does not come
   // round or has never been kept.
   int kept = 0;
   bool done = false;

   // The fields written at the end of the line. Each is empty where the line did not name it.
   std::string from;
   std::string to;
   std::string on;
   std::string at;
   std::string deadline;
   std::string priority;
   std::vector<std::string> every;
};

std::vector<Task> readTasks(const std::string &path);
std::vector<Task> parseTasks(const std::string &contents);

// Whether the task belongs on the date, which is what from, to, on and every decide between them.
bool taskOnDay(const Task &task, const std::string &date);

// Whether a list of day names covers the date. The names are "mon" through "sun", or one of
// "weekdays", "weekends" and "everyday", and an empty list covers every day. This is what a task's
// every field says and what a box's days field says, in the one vocabulary.
bool comesRoundOn(const std::vector<std::string> &every, const std::string &date);

// The minute of the day a "HH:MM" reading names, and zero where it names none.
int minuteOfReading(const std::string &reading);

// The position of the list of fields at the end of the text, or the length of the text where it
// carries none.
size_t fieldsStart(const std::string &text);

// The choices that hold what was typed, wherever they hold it, with the ones that open with it
// first since that is still the likeliest thing meant. Order is otherwise the order they came in.
// Everything typed is matched, so a chain with a space in it is matched whole.
std::vector<std::string> matching(const std::vector<std::string> &choices, const std::string &typed);

// What completing at a point in a line of the task list offers. Which list applies is decided by
// what is already on the line: the chains between the box and the bar, the field names inside the
// braces at the end, the words a field takes after its equals, and the whole shape of a line where
// there is nothing on it yet.
struct Completion
{
   // The stretch of the line a choice replaces.
   size_t from = 0;
   size_t length = 0;
   // What may go there, in the order it is offered. Empty where nothing does.
   std::vector<std::string> choices;
   // True where a choice is a whole task line rather than one word of one.
   bool skeleton = false;
};

// Today is passed in rather than read from the clock, so a date a field wants is offered in the
// form the parser takes and this stays the same function every time it is called.
Completion completeTask(const std::string &line, size_t at, const std::vector<std::string> &chains, const std::string &today);

}  // namespace timelog
