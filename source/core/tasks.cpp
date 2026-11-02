#include "timelog/tasks.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

namespace timelog
{

namespace
{

std::vector<std::string> readLines(const std::string &path)
{
   std::vector<std::string> held;
   std::ifstream file(path);
   if (!file) return held;
   std::string line;
   while (std::getline(file, line))
   {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      held.push_back(line);
   }
   return held;
}

bool writeLines(const std::string &path, const std::vector<std::string> &lines)
{
   std::ofstream file(path, std::ios::trunc);
   if (!file) return false;
   for (const auto &line : lines) file << line << "\n";
   return file.good();
}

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
   {
      task.next = std::stoi(text.substr(1, close - 1));
      text = trimmed(text.substr(close + 2));
   }
   if (isStamp(text))
   {
      task.created = text.substr(0, stampLength);
      text = trimmed(text.substr(stampLength));
   }
   task.text = text;
   return task;
}

// The line a task is written as. A done task is out of the order of what to do next.
std::string lineOf(const Task &task)
{
   const std::string text = (task.created.empty() ? std::string() : task.created + " ") + task.text;
   if (task.done) return "x " + (task.closed.empty() ? std::string() : task.closed + " ") + text;
   if (task.next > 0) return "[" + std::to_string(task.next) + "] " + text;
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

std::string lastTag(const std::string &text)
{
   const std::vector<std::string> tags = taskTags(text);
   return tags.size() < 2 ? std::string() : tags.back();
}

// The open tasks under one first tag, in lower case, in the order of what to do next, first to
// last. Two that carry the same number stand in the order of the file.
std::vector<Task> nextOf(const std::vector<std::string> &lines, const std::string &first)
{
   std::vector<Task> held;
   for (size_t at = 0; at < lines.size(); ++at)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (!task.text.empty() && !task.done && task.next > 0 && lower(firstTag(task.text)) == first) held.push_back(task);
   }
   std::stable_sort(held.begin(), held.end(), [](const Task &a, const Task &b) { return a.next < b.next; });
   return held;
}

// Numbers the open tasks of each first tag in the order of what to do next from one with no gaps,
// and takes the number off a done task, before the lines are written.
bool writeTasks(const std::string &path, std::vector<std::string> &lines)
{
   std::vector<std::string> firsts;
   for (size_t at = 0; at < lines.size(); ++at)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (task.text.empty() || task.next == 0) continue;
      if (task.done)
      {
         lines[at] = lineOf(task);
         continue;
      }
      const std::string first = lower(firstTag(task.text));
      if (std::find(firsts.begin(), firsts.end(), first) == firsts.end()) firsts.push_back(first);
   }
   for (const auto &first : firsts)
   {
      int number = 0;
      for (Task task : nextOf(lines, first))
      {
         task.next = ++number;
         lines[static_cast<size_t>(task.line - 1)] = lineOf(task);
      }
   }
   return writeLines(path, lines);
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
   struct Section
   {
      TaskSection section;
      std::vector<Task> all;
   };
   struct Group
   {
      TaskGroup group;
      std::vector<Task> all;
      std::vector<std::string> keys;
      std::vector<Section> sections;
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
      group.all.push_back(task);

      const std::string sectionKey = lower(lastTag(task.text));
      auto at = std::find(group.keys.begin(), group.keys.end(), sectionKey);
      if (at == group.keys.end())
      {
         group.keys.push_back(sectionKey);
         Section section;
         section.section.name = lastTag(task.text);
         section.section.tags = joined(taskTags(task.text));
         group.sections.push_back(section);
         at = group.keys.end() - 1;
      }
      Section &section = group.sections[static_cast<size_t>(at - group.keys.begin())];
      section.all.push_back(task);
      section.section.tasks.push_back(task);
   }

   const auto mean = [](const std::vector<Task> &all)
   {
      double sum = 0;
      for (const auto &task : all) sum += task.line;
      return all.empty() ? 0.0 : sum / static_cast<double>(all.size());
   };

   std::vector<TaskGroup> ordered;
   std::stable_sort(groups.begin(), groups.end(), [&](const Group &a, const Group &b)
                    {
      if (a.group.now != b.group.now) return a.group.now;
      return mean(a.all) < mean(b.all); });
   for (auto &group : groups)
   {
      // The tasks with only the first tag stand straight under the heading, ahead of the
      // headings of the second level, the way the items of an outline come before its
      // subheadings.
      std::stable_sort(group.sections.begin(), group.sections.end(), [&](const Section &a, const Section &b)
                       {
         if (a.section.name.empty() != b.section.name.empty()) return a.section.name.empty();
         return mean(a.all) < mean(b.all); });
      for (auto &section : group.sections)
      {
         std::stable_partition(section.section.tasks.begin(), section.section.tasks.end(), [](const Task &task) { return !task.done; });
         group.group.sections.push_back(section.section);
      }
      ordered.push_back(group.group);
   }
   return ordered;
}

bool setTaskDone(const std::string &path, int line, bool done, const std::string &closed)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   Task task = readLine(held, line);
   if (task.text.empty()) return false;
   task.done = done;
   task.closed = done ? closed : std::string();
   held = lineOf(task);
   return writeTasks(path, lines);
}

bool editTask(const std::string &path, int line, const std::string &text)
{
   const std::string said = trimmed(text);
   if (said.empty()) return false;
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   Task task = readLine(held, line);
   if (task.text.empty()) return false;
   task.text = said;
   held = lineOf(task);
   return writeTasks(path, lines);
}

bool addTask(const std::string &path, const std::string &text, const std::string &created)
{
   const std::string said = trimmed(text);
   if (said.empty()) return false;
   std::vector<std::string> lines = readLines(path);

   const std::string first = lower(firstTag(said));
   const std::string tags = lower(joined(taskTags(said)));
   size_t afterFirst = lines.size();
   size_t afterTags = lines.size();
   bool sharesFirst = false;
   bool sharesTags = false;
   for (size_t at = 0; at < lines.size(); ++at)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (task.text.empty() || first.empty()) continue;
      if (lower(firstTag(task.text)) == first)
      {
         afterFirst = at + 1;
         sharesFirst = true;
      }
      if (lower(joined(taskTags(task.text))) == tags)
      {
         afterTags = at + 1;
         sharesTags = true;
      }
   }
   size_t after = lines.size();
   if (sharesTags) after = afterTags;
   else if (sharesFirst) after = afterFirst;
   lines.insert(lines.begin() + static_cast<long>(after), created.empty() ? said : created + " " + said);
   return writeTasks(path, lines);
}

bool removeTask(const std::string &path, int line)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   lines.erase(lines.begin() + (line - 1));
   return writeTasks(path, lines);
}

bool moveTask(const std::string &path, int line, int to)
{
   std::vector<std::string> lines = readLines(path);
   const auto taskAt = [&lines](int number)
   { return number < 1 || static_cast<size_t>(number) > lines.size() ? Task() : readLine(lines[static_cast<size_t>(number - 1)], number); };
   const auto key = [](const Task &task)
   { return lower(firstTag(task.text)) + "\n" + lower(lastTag(task.text)); };
   const Task one = taskAt(line);
   const Task target = taskAt(to);
   if (one.text.empty() || target.text.empty() || one.done || target.done || key(one) != key(target)) return false;

   // The open tasks of the section change places among the lines they already hold, so every
   // other line stays where it is.
   std::vector<size_t> places;
   for (size_t at = 0; at < lines.size(); ++at)
   {
      const Task task = readLine(lines[at], static_cast<int>(at + 1));
      if (!task.text.empty() && !task.done && key(task) == key(one)) places.push_back(at);
   }
   std::vector<std::string> order;
   for (const size_t at : places) order.push_back(lines[at]);
   const auto from = order.begin() + (std::find(places.begin(), places.end(), static_cast<size_t>(line - 1)) - places.begin());
   const auto into = order.begin() + (std::find(places.begin(), places.end(), static_cast<size_t>(to - 1)) - places.begin());
   if (from < into)
      std::rotate(from, from + 1, into + 1);
   else
      std::rotate(into, from, from + 1);
   for (size_t at = 0; at < places.size(); ++at) lines[places[at]] = order[at];
   return writeTasks(path, lines);
}

bool setTaskNext(const std::string &path, int line, bool next)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   Task task = readLine(lines[static_cast<size_t>(line - 1)], line);
   if (task.text.empty() || task.done) return false;
   const std::vector<Task> order = nextOf(lines, lower(firstTag(task.text)));
   task.next = next ? (order.empty() ? 1 : order.back().next + 1) : 0;
   lines[static_cast<size_t>(line - 1)] = lineOf(task);
   return writeTasks(path, lines);
}

bool moveNext(const std::string &path, int line, int to)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   const Task one = readLine(lines[static_cast<size_t>(line - 1)], line);
   std::vector<Task> order = nextOf(lines, lower(firstTag(one.text)));
   const auto from = std::find_if(order.begin(), order.end(), [line](const Task &task) { return task.line == line; });
   const auto into = std::find_if(order.begin(), order.end(), [to](const Task &task) { return task.line == to; });
   if (from == order.end() || into == order.end()) return false;
   if (from < into) std::rotate(from, from + 1, into + 1);
   else std::rotate(into, from, from + 1);
   for (size_t place = 0; place < order.size(); ++place)
   {
      order[place].next = static_cast<int>(place + 1);
      lines[static_cast<size_t>(order[place].line - 1)] = lineOf(order[place]);
   }
   return writeTasks(path, lines);
}

}  // namespace timelog
