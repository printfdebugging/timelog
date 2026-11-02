// Reading and changing tasks.txt, the list of things to do.
//
// Each line is one task, written as tags and then the task itself, each piece separated from the
// next by a colon and a space: "office: cool: review the patch". The last ": " separates the tags
// from the task, so that line has the tags "office" and "cool" and the task "review the patch". A
// line with no ": " is a task with no tags. A line that opens with "x " is a task that is done.
// Blank lines and lines that open with "#" are not tasks.
//
// An open task can stand in the order of what to do next under its first tag. Its place in that
// order is written as a number in brackets in front of it: "[2] office: cool: review the patch".
//
// A line may say when it was written, as a date and a time in front of its tags: "2026-11-02 09:00
// office: cool: review the patch". A done line may also say when it was closed, as a date and a
// time straight after the mark and ahead of the time it was written:
// "x 2026-11-02 14:30 2026-11-02 09:00 office: cool: review the patch".

#pragma once

#include <string>
#include <vector>

namespace timelog
{

struct Task
{
   // The line of tasks.txt the task was read from, counting from one.
   int line = 0;
   // The whole line, tags and task, without the mark that says it is done.
   std::string text;
   bool done = false;
   // When a done task was closed, as "YYYY-MM-DD HH:MM", and empty where the line does not say.
   std::string closed;
   // When the task was written, the same way, and empty where the line does not say.
   std::string created;
   // The place of the task in the order of what to do next, counting from one, and 0 for a task
   // that is not in it.
   int next = 0;
};

// The tasks under one first tag that share a last tag.
struct TaskSection
{
   // The last tag, and empty for the tasks that have only the one tag.
   std::string name;
   // The tags of the first task in the section, joined by ": ".
   std::string tags;
   // The open tasks first and then the done ones, each in the order of the file.
   std::vector<Task> tasks;
};

// The tasks that share a first tag.
struct TaskGroup
{
   // The first tag as the first task under it writes it, and empty for the tasks with no tags.
   std::string category;
   // True where the first tag is the first word of an event happening now.
   bool now = false;
   std::vector<TaskSection> sections;
};

std::vector<Task> parseTasks(const std::string &contents);
std::vector<Task> readTasks(const std::string &path);

// The tags of a task, first to last, and the task itself.
std::vector<std::string> taskTags(const std::string &text);
std::string taskEntry(const std::string &text);

// The tasks under their first tag, and under that, their last tag.
//
// A group that matches one of the given words comes first. A first tag matches a word when the
// two are the same apart from case. Otherwise one group comes before another when, on average,
// its tasks stand higher in the file, so a group most of whose tasks are written above the tasks
// of another is listed above it. Inside a group, the tasks with only the first tag come first,
// and the sections after them are ordered the same way as the groups.
std::vector<TaskGroup> groupTasks(const std::vector<Task> &tasks, const std::vector<std::string> &nowWords);

// Marks the task on that line as done, closed at the time given, or as open again.
bool setTaskDone(const std::string &path, int line, bool done, const std::string &closed = std::string());

// Puts new words on the task on that line. A task that was done stays done.
bool editTask(const std::string &path, int line, const std::string &text);

// Puts a new open task in the file. It goes under the last task with the same tags, or failing
// that under the last task with the same first tag, so tasks that belong together stay together.
// It goes at the end of the file where no task shares its first tag.
bool addTask(const std::string &path, const std::string &text, const std::string &created = std::string());

// Moves the open task on that line to where the open task on the other line stands, and those
// between the two along by one. Both have to be in the same section. The tasks of the section
// change places among the lines they hold already, so the sections keep their order.
bool moveTask(const std::string &path, int line, int to);

// Puts the open task on that line at the end of the order of what to do next under its first tag,
// or takes it out.
bool setTaskNext(const std::string &path, int line, bool next);

// Moves the task on that line to the place in the order of what to do next that the task on the
// other line holds, and those between the two along by one. Both have to share a first tag.
bool moveNext(const std::string &path, int line, int to);

// Takes the line out of the file.
bool removeTask(const std::string &path, int line);

}  // namespace timelog
