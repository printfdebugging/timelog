// Reading and changing tasks.txt, the list of things to do.
//
// Each line is one task, written as tags and then the task itself, each piece separated from the
// next by a colon and a space: "office: cool: review the patch". The last ": " separates the tags
// from the task, so that line has the tags "office" and "cool" and the task "review the patch". A
// line with no ": " is a task with no tags. A line that opens with "x " is a task that is done.
// Blank lines and lines that open with "#" are not tasks.
//
// A line that opens with "goal: " is a goal rather than a task: "goal: office: cool: land the
// comments panel". A task belongs to the nearest goal above it in the file that shares its first
// tag, and a task with no such goal above it belongs to none. The goals of a first tag are meant
// to be reached in the order of the file, and the tasks of a goal done in the order of the file.
//
// A goal whose line goes on with "later: " is put off for later, and its tasks still belong to it:
// "goal: later: office: cool: rework the sidebar". Every other goal is for now.
//
// A line may say when it was written, as a date and a time in front of the rest: "2026-11-02 09:00
// goal: office: cool: land the comments panel". A done line may also say when it was closed, as a
// date and a time straight after the mark and ahead of the time it was written:
// "x 2026-11-02 14:30 2026-11-02 09:00 goal: office: cool: land the comments panel".
//
// A number in brackets after the mark, "[2] office: cool: review the patch", was once a place in
// an order of what to do next. It is read past and left out when the line is written again.

#pragma once

#include <string>
#include <vector>

#include "timelog/files.hpp"

namespace timelog
{

struct Task
{
   // The line of tasks.txt the task was read from, counting from one.
   int line = 0;
   // The whole line, tags and task, without the marks and times in front of it.
   std::string text;
   bool done = false;
   // True for a goal.
   bool goal = false;
   // True for a goal put off for later.
   bool later = false;
   // When a done task was closed, as "YYYY-MM-DD HH:MM", and empty where the line does not say.
   std::string closed;
   // When the task was written, the same way, and empty where the line does not say.
   std::string created;
};

// A goal and the tasks that belong to it, in the order of the file.
struct TaskGoal
{
   Task goal;
   std::vector<Task> tasks;
};

// The tasks and goals that share a first tag.
struct TaskGroup
{
   // The first tag as the first line under it writes it, and empty for the tasks with no tags.
   std::string category;
   // True where the first tag is the first word of an event happening now.
   bool now = false;
   // The tasks that belong to no goal, in the order of the file.
   std::vector<Task> loose;
   std::vector<TaskGoal> goals;
};

std::vector<Task> parseTasks(const std::string &contents);
std::vector<Task> readTasks(const std::string &path);

// The tags of a task, first to last, and the task itself.
std::vector<std::string> taskTags(const std::string &text);
std::string taskEntry(const std::string &text);

// The tasks and goals under their first tag.
//
// A group that matches one of the given words comes first. A first tag matches a word when the
// two are the same apart from case. Otherwise one group comes before another when, on average,
// its lines stand higher in the file, so a group most of whose lines are written above those of
// another is listed above it.
std::vector<TaskGroup> groupTasks(const std::vector<Task> &tasks, const std::vector<std::string> &nowWords);

// Marks the task on that line as done, closed at the time given, or as open again.
bool setTaskDone(Files &files, const std::string &name, int line, bool done, const std::string &closed = std::string());

// Puts new words on the task on that line. A task that was done stays done.
bool editTask(Files &files, const std::string &name, int line, const std::string &text);

// Puts a new open task in the file. It goes at the end of the first open goal of its first tag
// that is put off for later, or is not, as asked. Where its first tag has no such goal it goes ahead of the goals of that tag, under the last
// task with the same tags, or failing that under the last task with the same first tag. It goes
// at the end of the file where no line shares its first tag.
bool addTask(Files &files, const std::string &name, const std::string &text, const std::string &created = std::string(), bool later = false);

// Puts a new open goal in the file, after the last line of its first tag, so it comes last among
// the goals of that tag. It goes at the end of the file where no line shares its first tag.
bool addGoal(Files &files, const std::string &name, const std::string &text, const std::string &created = std::string(), bool later = false);

// Puts the goal on that line off for later, or brings it back.
bool setGoalLater(Files &files, const std::string &name, int line, bool later);

// Moves the task on that line to just after, or just before, the line given, which has to share
// its first tag. The goal the task belongs to is then the one above its new place.
bool moveTask(Files &files, const std::string &name, int line, int anchor, bool after);

// Moves the goal on that line, with its tasks, to where the goal on the other line stands, and the
// goals between the two along by one. Both have to share a first tag. The lines of the first tag
// change places among the lines they hold already, so every other line stays where it is.
bool moveGoal(Files &files, const std::string &name, int line, int to);

// Takes the line out of the file.
bool removeTask(Files &files, const std::string &name, int line);

}  // namespace timelog
