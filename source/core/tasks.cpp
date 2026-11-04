#include "timelog/tasks.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace timelog
{

namespace
{

std::string trimmed(const std::string &text)
{
   size_t from = 0;
   size_t to = text.size();
   while (from < to && std::isspace(static_cast<unsigned char>(text[from]))) from += 1;
   while (to > from && std::isspace(static_cast<unsigned char>(text[to - 1]))) to -= 1;
   return text.substr(from, to - from);
}

std::string lower(std::string text)
{
   for (auto &one : text) one = static_cast<char>(std::tolower(static_cast<unsigned char>(one)));
   return text;
}

// "YYYY-MM-DD HH:MM" and a space, at the start of the text.
constexpr size_t stampLength = 16;
bool isStamp(const std::string &text)
{
   const std::string shape = "dddd-dd-dd dd:dd ";
   if (text.size() <= shape.size()) return false;
   for (size_t at = 0; at < shape.size(); ++at)
   {
      const bool digit = std::isdigit(static_cast<unsigned char>(text[at]));
      if (shape[at] == 'd' ? !digit : text[at] != shape[at]) return false;
   }
   return true;
}

const std::string goalMark = "goal: ";
const std::string laterMark = "later: ";

bool opensWith(const std::string &text, const std::string &mark)
{
   return text.size() > mark.size() && text.compare(0, mark.size(), mark) == 0;
}

// The task a line holds, and a task with no text where the line holds none.
Task readLine(const std::string &line, int number)
{
   Task task;
   task.line = number;
   std::string text = trimmed(line);
   if (text.empty() || text.front() == '#') return task;
   if (text.size() > 2 && text[0] == 'x' && text[1] == ' ')
   {
      task.done = true;
      text = trimmed(text.substr(2));
      if (isStamp(text))
      {
         task.closed = text.substr(0, stampLength);
         text = trimmed(text.substr(stampLength));
      }
   }
   const auto close = text.find("] ");
   if (text.size() > 3 && text.front() == '[' && close != std::string::npos && close > 1
       && std::all_of(text.begin() + 1, text.begin() + static_cast<long>(close), [](char one) { return std::isdigit(static_cast<unsigned char>(one)); }))
      text = trimmed(text.substr(close + 2));
   if (isStamp(text))
   {
      task.created = text.substr(0, stampLength);
      text = trimmed(text.substr(stampLength));
   }
   if (opensWith(text, goalMark))
   {
      task.goal = true;
      text = trimmed(text.substr(goalMark.size()));
      if (opensWith(text, laterMark))
      {
         task.later = true;
         text = trimmed(text.substr(laterMark.size()));
      }
   }
   task.text = text;
   return task;
}

std::string lineOf(const Task &task)
{
   const std::string text = (task.created.empty() ? std::string() : task.created + " ") + (task.goal ? goalMark + (task.later ? laterMark : std::string()) : std::string()) + task.text;
   if (task.done) return "x " + (task.closed.empty() ? std::string() : task.closed + " ") + text;
   return text;
}

std::string joined(const std::vector<std::string> &pieces)
{
   std::string held;
   for (const auto &piece : pieces) held += (held.empty() ? "" : ": ") + piece;
   return held;
}

std::string firstTag(const std::string &text)
{
   const std::vector<std::string> tags = taskTags(text);
   return tags.empty() ? std::string() : tags.front();
}

// The lines of the file that hold a task or a goal under the first tag, in lower case.
std::vector<size_t> linesOf(const std::vector<std::string> &lines, const std::string &first)
{
   std::vector<size_t> held;
   for (size_t at = 0; at < lines.size(); ++at)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (!task.text.empty() && lower(firstTag(task.text)) == first) held.push_back(at);
   }
   return held;
}

Task taskAt(const std::vector<std::string> &lines, int number)
{
   return number < 1 || static_cast<size_t>(number) > lines.size() ? Task() : readLine(lines[static_cast<size_t>(number - 1)], number);
}

}  // namespace

std::vector<Task> parseTasks(const std::string &contents)
{
   std::vector<Task> tasks;
   std::istringstream stream(contents);
   std::string line;
   int number = 0;
   while (std::getline(stream, line))
   {
      number += 1;
      if (!line.empty() && line.back() == '\r') line.pop_back();
      Task task = readLine(line, number);
      if (!task.text.empty()) tasks.push_back(task);
   }
   return tasks;
}

std::vector<Task> readTasks(const std::string &path)
{
   std::ifstream file(path);
   if (!file) return {};
   std::ostringstream text;
   text << file.rdbuf();
   return parseTasks(text.str());
}

std::vector<std::string> taskTags(const std::string &text)
{
   std::vector<std::string> pieces;
   size_t from = 0;
   for (size_t at = text.find(": "); at != std::string::npos; at = text.find(": ", from))
   {
      pieces.push_back(trimmed(text.substr(from, at - from)));
      from = at + 2;
   }
   return pieces;
}

std::string taskEntry(const std::string &text)
{
   const auto at = text.rfind(": ");
   return trimmed(at == std::string::npos ? text : text.substr(at + 2));
}

std::vector<TaskGroup> groupTasks(const std::vector<Task> &tasks, const std::vector<std::string> &nowWords)
{
   struct Group
   {
      TaskGroup group;
      double lines = 0;
      int count = 0;
   };

   std::vector<Group> groups;
   std::vector<std::string> keys;
   for (const auto &task : tasks)
   {
      const std::string key = lower(firstTag(task.text));
      auto found = std::find(keys.begin(), keys.end(), key);
      if (found == keys.end())
      {
         keys.push_back(key);
         Group group;
         group.group.category = firstTag(task.text);
         for (const auto &word : nowWords)
            if (!key.empty() && lower(word) == key) group.group.now = true;
         groups.push_back(group);
         found = keys.end() - 1;
      }
      Group &group = groups[static_cast<size_t>(found - keys.begin())];
      group.lines += task.line;
      group.count += 1;
      if (task.goal)
         group.group.goals.push_back({ task, {} });
      else if (group.group.goals.empty())
         group.group.loose.push_back(task);
      else
         group.group.goals.back().tasks.push_back(task);
   }

   std::stable_sort(groups.begin(), groups.end(), [](const Group &a, const Group &b)
                    {
      if (a.group.now != b.group.now) return a.group.now;
      return a.lines / a.count < b.lines / b.count; });
   std::vector<TaskGroup> ordered;
   for (const auto &group : groups) ordered.push_back(group.group);
   return ordered;
}

bool setTaskDone(Files &files, const std::string &name, int line, bool done, const std::string &closed)
{
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   Task task = taskAt(lines, line);
   if (task.text.empty()) return false;
   task.done = done;
   task.closed = done ? closed : std::string();
   lines[static_cast<size_t>(line - 1)] = lineOf(task);
   return files.write(name, joinLines(lines));
}

bool setGoalLater(Files &files, const std::string &name, int line, bool later)
{
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   Task goal = taskAt(lines, line);
   if (!goal.goal) return false;
   goal.later = later;
   lines[static_cast<size_t>(line - 1)] = lineOf(goal);
   return files.write(name, joinLines(lines));
}

bool editTask(Files &files, const std::string &name, int line, const std::string &text)
{
   const std::string said = trimmed(text);
   if (said.empty()) return false;
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   Task task = taskAt(lines, line);
   if (task.text.empty()) return false;
   task.text = said;
   lines[static_cast<size_t>(line - 1)] = lineOf(task);
   return files.write(name, joinLines(lines));
}

bool addTask(Files &files, const std::string &name, const std::string &text, const std::string &created, bool later)
{
   Task task;
   task.text = trimmed(text);
   task.created = created;
   if (task.text.empty()) return false;
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));

   const std::string first = lower(firstTag(task.text));
   const std::string tags = lower(joined(taskTags(task.text)));
   size_t after = lines.size();
   size_t afterFirst = lines.size();
   size_t afterTags = lines.size();
   size_t firstGoal = lines.size();
   bool sharesFirst = false;
   bool sharesTags = false;
   bool inOpenGoal = false;
   bool openGoalFound = false;
   for (const size_t at : first.empty() ? std::vector<size_t>() : linesOf(lines, first))
   {
      const Task held = readLine(lines[at], static_cast<int>(at + 1));
      if (held.goal)
      {
         if (firstGoal == lines.size()) firstGoal = at;
         inOpenGoal = !openGoalFound && !held.done && held.later == later;
         openGoalFound = openGoalFound || inOpenGoal;
      }
      if (inOpenGoal) after = at + 1;
      if (firstGoal != lines.size()) continue;
      afterFirst = at + 1;
      sharesFirst = true;
      if (lower(joined(taskTags(held.text))) == tags)
      {
         afterTags = at + 1;
         sharesTags = true;
      }
   }
   if (!openGoalFound)
   {
      after = lines.size();
      if (sharesTags) after = afterTags;
      else if (sharesFirst) after = afterFirst;
      else if (firstGoal != lines.size()) after = firstGoal;
   }
   lines.insert(lines.begin() + static_cast<long>(after), lineOf(task));
   return files.write(name, joinLines(lines));
}

bool addGoal(Files &files, const std::string &name, const std::string &text, const std::string &created, bool later)
{
   Task goal;
   goal.text = trimmed(text);
   goal.created = created;
   goal.goal = true;
   goal.later = later;
   if (goal.text.empty()) return false;
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   const std::vector<size_t> held = linesOf(lines, lower(firstTag(goal.text)));
   const size_t after = held.empty() ? lines.size() : held.back() + 1;
   lines.insert(lines.begin() + static_cast<long>(after), lineOf(goal));
   return files.write(name, joinLines(lines));
}

bool moveTask(Files &files, const std::string &name, int line, int anchor, bool after)
{
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   const Task one = taskAt(lines, line);
   const Task target = taskAt(lines, anchor);
   if (one.text.empty() || one.goal || target.text.empty() || line == anchor) return false;
   if (lower(firstTag(one.text)) != lower(firstTag(target.text))) return false;

   const std::string moved = lines[static_cast<size_t>(line - 1)];
   lines.erase(lines.begin() + (line - 1));
   const int place = (anchor > line ? anchor - 1 : anchor) - 1 + (after ? 1 : 0);
   lines.insert(lines.begin() + place, moved);
   return files.write(name, joinLines(lines));
}

bool moveGoal(Files &files, const std::string &name, int line, int to)
{
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   const Task one = taskAt(lines, line);
   const Task target = taskAt(lines, to);
   if (!one.goal || !target.goal) return false;
   const std::string first = lower(firstTag(one.text));
   if (lower(firstTag(target.text)) != first) return false;

   // The lines of the first tag, cut into the run ahead of its first goal and one run for each
   // goal. The runs of the goals change places, and the lines go back into the places they held.
   const std::vector<size_t> places = linesOf(lines, first);
   std::vector<std::string> ahead;
   std::vector<std::vector<std::string>> runs;
   size_t from = 0;
   size_t into = 0;
   for (const size_t at : places)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (task.goal)
      {
         if (static_cast<int>(at + 1) == line) from = runs.size();
         if (static_cast<int>(at + 1) == to) into = runs.size();
         runs.push_back({});
      }
      (runs.empty() ? ahead : runs.back()).push_back(lines[at]);
   }
   if (from < into)
      std::rotate(runs.begin() + static_cast<long>(from), runs.begin() + static_cast<long>(from) + 1, runs.begin() + static_cast<long>(into) + 1);
   else
      std::rotate(runs.begin() + static_cast<long>(into), runs.begin() + static_cast<long>(from), runs.begin() + static_cast<long>(from) + 1);

   std::vector<std::string> order = ahead;
   for (const auto &run : runs) order.insert(order.end(), run.begin(), run.end());
   for (size_t at = 0; at < places.size(); ++at) lines[places[at]] = order[at];
   return files.write(name, joinLines(lines));
}

bool removeTask(Files &files, const std::string &name, int line)
{
   std::vector<std::string> lines = splitLines(files.read(name).value_or(std::string()));
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   lines.erase(lines.begin() + (line - 1));
   return files.write(name, joinLines(lines));
}

}  // namespace timelog
