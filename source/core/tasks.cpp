#include "timelog/tasks.hpp"

#include "timelog/civil.hpp"

#include <array>
#include <fstream>
#include <regex>
#include <sstream>

namespace timelog
{

namespace
{

// A line of the task list: a box, then the chain, a bar and the words.
const std::regex &taskPattern()
{
   static const std::regex held(R"(^[ \t]*-[ \t]*\[([^\]]*)\][ \t]*(.*)$)");
   return held;
}

// The day and time a kept one-off was stamped with, which sits between the box and the chain.
const std::regex &stampedPattern()
{
   static const std::regex held(R"(^(\d{4}-\d{2}-\d{2} \d{2}:\d{2}) (.*)$)");
   return held;
}

std::string trimmed(const std::string &text)
{
   const auto first = text.find_first_not_of(" \t\r\n");
   if (first == std::string::npos) return std::string();
   const auto last = text.find_last_not_of(" \t\r\n");
   return text.substr(first, last - first + 1);
}

// One value of a field list: a quoted string, a braced list of them, or a bare word. Moves the
// cursor past what it read.
std::vector<std::string> readValue(const std::string &text, size_t *at)
{
   std::vector<std::string> held;
   while (*at < text.size() && std::isspace(static_cast<unsigned char>(text[*at]))) *at += 1;
   if (*at >= text.size()) return held;

   if (text[*at] == '"')
   {
      *at += 1;
      std::string one;
      while (*at < text.size() && text[*at] != '"')
      {
         if (text[*at] == '\\' && *at + 1 < text.size()) *at += 1;
         one.push_back(text[*at]);
         *at += 1;
      }
      if (*at < text.size()) *at += 1;
      held.push_back(one);
      return held;
   }

   if (text[*at] == '{')
   {
      *at += 1;
      while (*at < text.size() && text[*at] != '}')
      {
         const std::vector<std::string> inside = readValue(text, at);
         for (const auto &one : inside) held.push_back(one);
         while (*at < text.size() && (std::isspace(static_cast<unsigned char>(text[*at])) || text[*at] == ','))
            *at += 1;
         if (inside.empty()) break;
      }
      if (*at < text.size()) *at += 1;
      return held;
   }

   std::string one;
   while (*at < text.size() && !std::isspace(static_cast<unsigned char>(text[*at])) && text[*at] != '}' && text[*at] != '{' && text[*at] != ',')
   {
      one.push_back(text[*at]);
      *at += 1;
   }
   if (!one.empty()) held.push_back(one);
   return held;
}

void readFields(const std::string &text, Task *task)
{
   size_t at = 0;
   if (at < text.size() && text[at] == '{') at += 1;

   while (at < text.size())
   {
      while (at < text.size() && (std::isspace(static_cast<unsigned char>(text[at])) || text[at] == ','))
         at += 1;
      if (at >= text.size() || text[at] == '}') break;

      std::string name;
      while (at < text.size() && (std::isalnum(static_cast<unsigned char>(text[at])) || text[at] == '_'))
      {
         name.push_back(text[at]);
         at += 1;
      }

      while (at < text.size() && std::isspace(static_cast<unsigned char>(text[at]))) at += 1;
      if (at >= text.size() || text[at] != '=')
      {
         // Anything that is not a name and an equals sign is stepped over, so a line with a stray
         // word in its list still gives up the fields around it.
         std::vector<std::string> ignored = readValue(text, &at);
         (void) ignored;
         continue;
      }
      at += 1;

      const std::vector<std::string> value = readValue(text, &at);
      if (value.empty()) continue;

      if (name == "from")
         task->from = value.front();
      else if (name == "to")
         task->to = value.front();
      else if (name == "on")
         task->on = value.front();
      else if (name == "at")
         task->at = value.front();
      else if (name == "deadline")
         task->deadline = value.front();
      else if (name == "priority")
         task->priority = value.front();
      else if (name == "every")
         task->every = value;
   }
}

int weekdayNumber(const std::string &name)
{
   static const std::array<const char *, 7> names = { "sun", "mon", "tue", "wed", "thu", "fri", "sat" };
   for (size_t at = 0; at < names.size(); ++at)
      if (name == names[at]) return static_cast<int>(at);
   return -1;
}

}  // namespace

bool comesRoundOn(const std::vector<std::string> &every, const std::string &date)
{
   if (every.empty()) return true;
   std::vector<std::string> named;
   if (every.size() == 1 && every.front() == "weekdays")
      named = { "mon", "tue", "wed", "thu", "fri" };
   else if (every.size() == 1 && every.front() == "weekends")
      named = { "sat", "sun" };
   else if (every.size() == 1 && every.front() == "everyday")
      return true;
   else
      named = every;

   const int weekday = weekdayOf(date);
   for (const auto &one : named)
      if (weekdayNumber(one) == weekday) return true;
   return false;
}

size_t fieldsStart(const std::string &text)
{
   const std::string held = trimmed(text);
   if (held.empty() || held.back() != '}') return text.size();

   int depth = 0;
   size_t index = held.size();
   while (index > 0)
   {
      index -= 1;
      if (held[index] == '}')
         depth += 1;
      else if (held[index] == '{')
      {
         depth -= 1;
         if (depth == 0) return index;
      }
   }
   return text.size();
}

int minuteOfReading(const std::string &reading)
{
   static const std::regex held(R"((\d{2}):(\d{2}))");
   std::smatch pieces;
   if (!std::regex_search(reading, pieces, held)) return 0;
   return std::stoi(pieces[1].str()) * 60 + std::stoi(pieces[2].str());
}

std::vector<Task> parseTasks(const std::string &contents)
{
   std::vector<Task> found;
   std::istringstream stream(contents);
   std::string text;
   int line = 0;

   static const std::regex bodyPattern(R"(^([^|]+?)[ \t]*\|[ \t]*(.*)$)");

   std::smatch pieces;
   while (std::getline(stream, text))
   {
      line += 1;
      if (!text.empty() && text.back() == '\r') text.pop_back();
      if (!std::regex_match(text, pieces, taskPattern())) continue;

      const std::string mark = trimmed(pieces[1].str());
      std::string rest = pieces[2].str();

      Task task;
      task.line = line;

      std::smatch stamped;
      if (std::regex_match(rest, stamped, stampedPattern()))
      {
         task.stamp = stamped[1].str();
         rest = stamped[2].str();
      }

      std::smatch body;
      if (!std::regex_match(rest, body, bodyPattern)) continue;

      task.chain = trimmed(body[1].str());
      const std::string said = trimmed(body[2].str());
      const size_t at = fieldsStart(said);
      task.text = trimmed(said.substr(0, at));
      if (at < said.size()) readFields(said.substr(at), &task);

      const bool counted = !mark.empty() && mark.find_first_not_of("0123456789") == std::string::npos;
      task.kept = counted ? std::stoi(mark) : 0;
      task.done = !mark.empty() && task.kept == 0;

      found.push_back(task);
   }

   return found;
}

std::vector<Task> readTasks(const std::string &path)
{
   std::ifstream file(path);
   if (!file) return std::vector<Task>();
   std::ostringstream held;
   held << file.rdbuf();
   return parseTasks(held.str());
}

namespace
{

// The words a field takes, and nothing for a field that takes a number or a time of its own.
std::vector<std::string> wordsFor(const std::string &field, const std::string &today)
{
   if (field == "every")
      return { "\"weekdays\"", "\"weekends\"", "\"everyday\"", "\"mon\"", "\"tue\"", "\"wed\"", "\"thu\"", "\"fri\"", "\"sat\"", "\"sun\"" };
   if (field == "from" || field == "to" || field == "on" || field == "deadline") return { "\"" + today + "\"" };
   return {};
}

}  // namespace

std::vector<std::string> matching(const std::vector<std::string> &choices, const std::string &typed)
{
   if (typed.empty()) return choices;

   std::vector<std::string> opens;
   std::vector<std::string> holds;
   for (const auto &one : choices)
   {
      const size_t at = one.find(typed);
      if (at == std::string::npos) continue;
      if (at == 0)
         opens.push_back(one);
      else
         holds.push_back(one);
   }

   opens.insert(opens.end(), holds.begin(), holds.end());
   return opens;
}

Completion completeTask(const std::string &line, size_t at, const std::vector<std::string> &chains, const std::string &today)
{
   Completion held;
   at = std::min(at, line.size());
   const std::string before = line.substr(0, at);

   // Nothing on the line at all, so the whole shape of one is what is offered. The line rather
   // than the part of it in front of the cursor, since the start of a line that already says
   // something is not a place another whole task goes.
   if (line.find_first_not_of(" \t") == std::string::npos)
   {
      held.from = 0;
      held.length = at;
      held.skeleton = true;
      for (const auto &chain : chains) held.choices.push_back("- [ ] " + chain + " | ");
      return held;
   }

   // One pass along the line says whether the point is inside the fields at the end of it, which
   // field is in hand, and whether a name or a value is wanted next.
   int depth = 0;
   bool quoted = false;
   bool wantsValue = false;
   std::string field;
   for (const char one : before)
   {
      if (one == '"')
      {
         quoted = !quoted;
         continue;
      }
      if (quoted) continue;

      if (one == '{')
      {
         depth += 1;
         if (depth == 1)
         {
            wantsValue = false;
            field.clear();
         }
      }
      else if (one == '}')
      {
         depth -= 1;
      }
      else if (one == '=' && depth == 1)
      {
         wantsValue = true;
      }
      else if (one == ',' && depth == 1)
      {
         wantsValue = false;
         field.clear();
      }
      else if (!wantsValue && depth >= 1 && (std::isalnum(static_cast<unsigned char>(one)) || one == '_'))
      {
         field.push_back(one);
      }
   }

   if (depth > 0)
   {
      // A word of a value runs back to whatever opened it, and a field name back over its letters.
      const std::string stops = wantsValue ? " \t,{=" : " \t,{=\"";
      size_t start = at;
      while (start > 0 && stops.find(before[start - 1]) == std::string::npos) start -= 1;
      const std::string typed = before.substr(start);

      held.from = start;
      held.length = at - start;
      const std::vector<std::string> offers = wantsValue ? wordsFor(field, today) : std::vector<std::string> { "from", "to", "on", "at", "every", "deadline", "priority" };
      held.choices = matching(offers, typed);
      return held;
   }

   // Between the box and the bar, which is where a chain goes. Past the bar the words are the
   // person's own and nothing is offered for them.
   const size_t box = before.find(']');
   if (box == std::string::npos) return held;
   if (before.find('|', box) != std::string::npos) return held;

   size_t start = box + 1;
   while (start < before.size() && (before[start] == ' ' || before[start] == '\t')) start += 1;
   if (start > at) return held;

   const std::string typed = before.substr(start);
   held.from = start;
   held.length = at - start;
   held.choices = matching(chains, typed);
   return held;
}

bool taskOnDay(const Task &task, const std::string &date)
{
   if (!task.from.empty())
   {
      // A date the same length as the field compares straight; a field that also names a time is
      // reached by hanging a character past every digit on the end of the date.
      if ((date + "~") <= task.from) return false;
   }
   else if (!task.on.empty())
   {
      if (date.compare(0, 10, task.on.substr(0, 10)) != 0) return false;
   }

   if (!task.to.empty() && date > task.to.substr(0, 10)) return false;
   return comesRoundOn(task.every, date);
}

}  // namespace timelog
