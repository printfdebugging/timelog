#include "timelog/planner.hpp"

#include <QVariantMap>

#include <algorithm>
#include <cctype>

namespace timelog
{

namespace
{

std::string lower(std::string text)
{
   for (auto &one : text) one = static_cast<char>(std::tolower(static_cast<unsigned char>(one)));
   return text;
}

std::string joined(const std::vector<std::string> &pieces, size_t from, size_t to)
{
   std::string held;
   for (size_t at = from; at < to && at < pieces.size(); ++at) held += (held.empty() ? "" : ": ") + pieces[at];
   return held;
}

QString timeText(std::time_t t, const char *format)
{
   std::tm held {};
#if defined(_WIN32)
   localtime_s(&held, &t);
#else
   localtime_r(&t, &held);
#endif
   char text[64];
   std::strftime(text, sizeof(text), format, &held);
   return QString::fromLocal8Bit(text);
}

}  // namespace

Planner::Planner(QObject *parent)
    : QObject(parent)
{
   theClock.setInterval(30 * 1000);
   connect(&theClock, &QTimer::timeout, this, &Planner::refresh);
   theClock.start();
}

void Planner::setFiles(std::shared_ptr<Files> files)
{
   theFiles = std::move(files);
   refresh();
}

void Planner::setEntries(const std::vector<Entry> &entries)
{
   theEntries = entries;
   refresh();
}

void Planner::refresh()
{
   layOutTasks(std::time(nullptr));
   emit changed();
}

void Planner::layOutTasks(std::time_t now)
{
   const std::vector<Task> tasks = parseTasks(theFiles ? theFiles->read("tasks.txt").value_or(std::string()) : std::string());
   const std::string nowStamp = timeText(now, "%Y-%m-%d %H:%M").toStdString();

   theChains.clear();
   const auto keep = [this](const std::string &chain)
   {
      if (std::find(theChains.begin(), theChains.end(), chain) == theChains.end()) theChains.push_back(chain);
   };
   for (const auto &task : tasks)
   {
      for (size_t at = task.text.find(": "); at != std::string::npos; at = task.text.find(": ", at + 2)) keep(task.text.substr(0, at));
      if (!task.done && !task.goal) keep(task.text);
   }

   // The label leaves out the tags the row above already shows: the first tag, which is the
   // heading, and as many more as the task shares with the goal it stands under.
   const auto taskOf = [](const Task &task, const std::vector<std::string> &above)
   {
      const std::vector<std::string> tags = taskTags(task.text);
      size_t shown = std::min<size_t>(1, tags.size());
      while (shown < tags.size() && shown < above.size() && lower(tags[shown]) == lower(above[shown])) shown += 1;
      return QVariantMap {
         { "line", task.line },
         { "text", QString::fromStdString(task.text) },
         { "entry", QString::fromStdString(taskEntry(task.text)) },
         { "label", QString::fromStdString(joined(tags, shown, tags.size())) },
         { "done", task.done },
      };
   };

   theGroups.clear();
   for (const auto &group : groupTasks(tasks))
   {
      QVariantList loose;
      for (const auto &task : group.loose) loose.append(taskOf(task, {}));
      QVariantList goals;
      for (const auto &goal : group.goals)
      {
         // The entries that are one of the tasks of the goal, logged while the goal was open.
         std::vector<std::string> own;
         QVariantList listed;
         for (const auto &task : goal.tasks)
         {
            own.push_back(lower(task.text));
            listed.append(taskOf(task, taskTags(goal.goal.text)));
         }
         const std::string until = goal.goal.done ? goal.goal.closed : nowStamp;
         int minutes = 0;
         for (const auto &entry : theEntries)
         {
            const std::string stamp = entry.date + " " + clockText(endedAt(entry));
            if (stamp <= goal.goal.created || (!until.empty() && stamp > until)) continue;
            if (std::find(own.begin(), own.end(), lower(entry.text)) != own.end()) minutes += entry.minutes;
         }
         const QString spent = minutes > 0 ? QString::fromStdString(spanText(minutes)) : QString();

         QVariantMap shown = taskOf(goal.goal, {});
         shown.insert("later", goal.goal.later);
         shown.insert("spent", spent);
         shown.insert("tasks", listed);
         goals.append(shown);
      }
      theGroups.append(QVariantMap {
          { "category", QString::fromStdString(group.category) },
          { "loose", loose },
          { "goals", goals },
      });
   }
}

bool Planner::setDone(int line, bool done)
{
   const bool written = theFiles && setTaskDone(*theFiles, "tasks.txt", line, done);
   refresh();
   return written;
}

bool Planner::setGoalDone(int line, bool done)
{
   const bool written = theFiles && setTaskDone(*theFiles, "tasks.txt", line, done, timeText(std::time(nullptr), "%Y-%m-%d %H:%M").toStdString());
   refresh();
   return written;
}

bool Planner::edit(int line, const QString &text)
{
   const bool written = theFiles && editTask(*theFiles, "tasks.txt", line, text.toStdString());
   refresh();
   return written;
}

bool Planner::add(const QString &text, bool later)
{
   const bool written = theFiles && addTask(*theFiles, "tasks.txt", text.toStdString(), std::string(), later);
   refresh();
   return written;
}

bool Planner::addGoal(const QString &text, bool later)
{
   const bool written = theFiles && timelog::addGoal(*theFiles, "tasks.txt", text.toStdString(), timeText(std::time(nullptr), "%Y-%m-%d %H:%M").toStdString(), later);
   refresh();
   return written;
}

bool Planner::setLater(int line, bool later)
{
   const bool written = theFiles && setGoalLater(*theFiles, "tasks.txt", line, later);
   refresh();
   return written;
}

bool Planner::remove(int line)
{
   const bool written = theFiles && removeTask(*theFiles, "tasks.txt", line);
   refresh();
   return written;
}

bool Planner::moveTask(int line, int anchor, bool after)
{
   const bool written = theFiles && timelog::moveTask(*theFiles, "tasks.txt", line, anchor, after);
   refresh();
   return written;
}

bool Planner::moveGoal(int line, int to)
{
   const bool written = theFiles && timelog::moveGoal(*theFiles, "tasks.txt", line, to);
   refresh();
   return written;
}

}  // namespace timelog
