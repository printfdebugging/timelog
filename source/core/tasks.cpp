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
   }
   task.text = text;
   return task;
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

bool setTaskDone(const std::string &path, int line, bool done)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   const Task task = readLine(held, line);
   if (task.text.empty()) return false;
   held = done ? "x " + task.text : task.text;
   return writeLines(path, lines);
}

bool editTask(const std::string &path, int line, const std::string &text)
{
   const std::string said = trimmed(text);
   if (said.empty()) return false;
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   const Task task = readLine(held, line);
   if (task.text.empty()) return false;
   held = task.done ? "x " + said : said;
   return writeLines(path, lines);
}

bool addTask(const std::string &path, const std::string &text)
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
   lines.insert(lines.begin() + static_cast<long>(after), said);
   return writeLines(path, lines);
}

bool removeTask(const std::string &path, int line)
{
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   lines.erase(lines.begin() + (line - 1));
   return writeLines(path, lines);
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
   return writeLines(path, lines);
}

}  // namespace timelog
