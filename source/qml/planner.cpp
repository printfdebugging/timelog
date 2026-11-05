#include "timelog/planner.hpp"

#include <QVariantMap>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>

namespace timelog
{

namespace
{

// How many days are shown, starting with today, and the fewest hours the timeline spans. The span
// grows to take in every timed event on show.
constexpr int shownDays = 2;
constexpr int fewestHours = 8;
constexpr int rowSeconds = 1800;
// Events are placed to the nearest five minutes, so two events that meet at a quarter hour do not
// share a row.
constexpr int slotSeconds = 300;
constexpr int slotsPerRow = rowSeconds / slotSeconds;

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

struct Placed
{
   const Occurrence *event;
   int top;
   int bottom;
   int lane = 0;
   int lanes = 1;
};

// Gives each event a lane, so events whose rows overlap stand side by side. A run of events that
// overlap one another shares one lane count.
void assignLanes(std::vector<Placed> &placed)
{
   std::vector<int> laneEnds;
   size_t runStart = 0;
   int runEnd = -1;
   const auto closeRun = [&](size_t until)
   {
      for (size_t at = runStart; at < until; ++at) placed[at].lanes = static_cast<int>(laneEnds.size());
      laneEnds.clear();
      runStart = until;
   };
   for (size_t at = 0; at < placed.size(); ++at)
   {
      Placed &one = placed[at];
      if (one.top >= runEnd)
      {
         closeRun(at);
         runEnd = -1;
      }
      size_t lane = laneEnds.size();
      for (size_t free = 0; free < laneEnds.size(); ++free)
      {
         if (laneEnds[free] <= one.top)
         {
            lane = free;
            break;
         }
      }
      if (lane == laneEnds.size()) laneEnds.push_back(one.bottom);
      else laneEnds[lane] = one.bottom;
      one.lane = static_cast<int>(lane);
      runEnd = std::max(runEnd, one.bottom);
   }
   closeRun(placed.size());
}

}  // namespace

Planner::Planner(QObject *parent)
    : QObject(parent)
{
   theClock.setInterval(30 * 1000);
   connect(&theClock, &QTimer::timeout, this, &Planner::refresh);
   theClock.start();
}

void Planner::setFiles(std::shared_ptr<Files> files, const std::vector<std::string> &calendars)
{
   theFiles = std::move(files);
   theCalendars.clear();
   for (const auto &name : calendars) theCalendars.push_back({ name, {}, false, {} });
   refresh();
}

void Planner::setEntries(const std::vector<Entry> &entries)
{
   theEntries = entries;
   refresh();
}

void Planner::refresh()
{
   QStringList missing;
   for (auto &source : theCalendars)
   {
      const bool own = std::filesystem::path(source.name).is_absolute();
      if (!own && !theFiles) continue;
      const auto text = own ? theDisk.read(source.name) : theFiles->read(source.name);
      if (!text)
      {
         missing.append(QString::fromStdString(own ? source.name : source.name + " in " + theFiles->where()));
         source.events.clear();
         source.read = false;
         continue;
      }
      if (!source.read || *text != source.text)
      {
         source.events = parseCalendar(*text);
         source.text = *text;
         source.read = true;
      }
   }
   theMissing = missing.join(", ");

   const std::time_t now = std::time(nullptr);
   theOccurrences.clear();
   for (size_t at = 0; at < theCalendars.size(); ++at)
   {
      for (auto one : occurrences(theCalendars[at].events, midnight(now, 0), midnight(now, shownDays)))
      {
         one.source = static_cast<int>(at);
         theOccurrences.push_back(one);
      }
   }
   std::stable_sort(theOccurrences.begin(), theOccurrences.end(), [](const Occurrence &a, const Occurrence &b)
                    {
      if (a.start != b.start) return a.start < b.start;
      return a.finish > b.finish; });

   layOutDays(now);
   layOutTasks(now);
   emit changed();
}

void Planner::layOutDays(std::time_t now)
{
   const std::time_t today = midnight(now, 0);

   // The hours the timeline covers take in every timed event on show and the half hour either
   // side of now, and are widened evenly on both sides to the fewest hours.
   double first = static_cast<double>(now - today) / 3600 - 0.5;
   double last = first + 1;
   for (int day = 0; day < shownDays; ++day)
   {
      const std::time_t start = midnight(now, day);
      const std::time_t finish = midnight(now, day + 1);
      for (const auto &one : theOccurrences)
      {
         if (one.allDay || one.start >= finish || one.finish <= start) continue;
         first = std::min(first, static_cast<double>(std::max(one.start, start) - start) / 3600);
         last = std::max(last, static_cast<double>(std::min(one.finish, finish) - start) / 3600);
      }
   }
   int from = static_cast<int>(std::floor(first));
   int to = static_cast<int>(std::ceil(last));
   const int shortBy = fewestHours - (to - from);
   if (shortBy > 0)
   {
      from -= shortBy / 2;
      to += shortBy - shortBy / 2;
   }
   if (from < 0)
   {
      to -= from;
      from = 0;
   }
   if (to > 24)
   {
      from = std::max(0, from - (to - 24));
      to = 24;
   }
   theFirstHour = from;
   theRows = (to - from) * 2;
   theNowRow = static_cast<double>(now - today) / rowSeconds - from * 2;
   theNowText = timeText(now, "%H:%M");

   theDays.clear();
   for (int day = 0; day < shownDays; ++day)
   {
      const std::time_t start = midnight(now, day);
      const std::time_t finish = midnight(now, day + 1);
      const int slotCount = theRows * slotsPerRow;
      const auto slotOf = [&](std::time_t t, bool up)
      {
         const double slot = static_cast<double>(std::clamp(t, start, finish) - start) / slotSeconds - from * 2 * slotsPerRow;
         return std::clamp(static_cast<int>(up ? std::ceil(slot) : std::floor(slot)), 0, slotCount);
      };

      QVariantList allDay;
      std::vector<Placed> placed;
      for (const auto &one : theOccurrences)
      {
         const bool here = one.start < finish && (one.finish > start || (one.finish == one.start && one.start >= start));
         if (!here) continue;
         if (one.allDay)
         {
            allDay.append(QVariantMap { { "title", QString::fromStdString(one.summary) }, { "source", one.source } });
            continue;
         }
         const int top = std::min(slotOf(one.start, false), slotCount - 1);
         placed.push_back({ &one, top, std::max(top + 1, slotOf(one.finish, true)) });
      }
      assignLanes(placed);

      QVariantList events;
      for (const auto &one : placed)
      {
         events.append(QVariantMap {
             { "title", QString::fromStdString(one.event->summary) },
             { "source", one.event->source },
             { "past", one.event->finish <= now },
             { "row", static_cast<double>(one.top) / slotsPerRow },
             { "span", static_cast<double>(one.bottom - one.top) / slotsPerRow },
             { "lane", one.lane },
             { "lanes", one.lanes },
         });
      }

      theDays.append(QVariantMap {
          { "label", timeText(start, "%a %d").toUpper() },
          { "weekday", timeText(start, "%A").toUpper() },
          { "day", timeText(start, "%e").trimmed() },
          { "today", day == 0 },
          { "allDay", allDay },
          { "events", events },
      });
   }
}

void Planner::layOutTasks(std::time_t now)
{
   // The categories on top are the first words of the events going on now, an all-day event of
   // today among them.
   std::vector<std::string> nowWords;
   for (const auto &one : theOccurrences)
      if (one.start <= now && now < one.finish) nowWords.push_back(firstWord(one.summary));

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
   for (const auto &group : groupTasks(tasks, nowWords))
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
          { "now", group.now },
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
