#include "timelog/planner.hpp"

#include <QVariantMap>

#include <algorithm>
#include <cmath>

namespace timelog
{

namespace
{

// How many days are shown, starting with today, and the fewest hours the timeline spans. The span
// grows to take in every timed event on show.
constexpr int shownDays = 2;
constexpr int fewestHours = 8;
constexpr int rowSeconds = 1800;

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

void Planner::setFiles(const std::vector<std::string> &calendars, const std::string &tasks)
{
   theCalendars.clear();
   for (const auto &path : calendars) theCalendars.push_back({ path, {}, false, {} });
   theTasksPath = tasks;
   refresh();
}

void Planner::refresh()
{
   QStringList missing;
   for (auto &source : theCalendars)
   {
      std::error_code trouble;
      const auto modified = std::filesystem::last_write_time(source.path, trouble);
      if (trouble)
      {
         missing.append(QString::fromStdString(source.path));
         source.events.clear();
         source.read = false;
         continue;
      }
      if (!source.read || modified != source.modified)
      {
         source.events = readCalendar(source.path);
         source.modified = modified;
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
      const auto rowOf = [&](std::time_t t, bool up)
      {
         const double row = static_cast<double>(std::clamp(t, start, finish) - start) / rowSeconds - from * 2;
         return std::clamp(static_cast<int>(up ? std::ceil(row) : std::floor(row)), 0, theRows);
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
         const int top = std::min(rowOf(one.start, false), theRows - 1);
         placed.push_back({ &one, top, std::max(top + 1, rowOf(one.finish, true)) });
      }
      assignLanes(placed);

      QVariantList events;
      for (const auto &one : placed)
      {
         events.append(QVariantMap {
             { "title", QString::fromStdString(one.event->summary) },
             { "source", one.event->source },
             { "past", one.event->finish <= now },
             { "row", one.top },
             { "span", one.bottom - one.top },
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

   const std::vector<Task> tasks = readTasks(theTasksPath);

   theChains.clear();
   const auto keep = [this](const std::string &chain)
   {
      if (std::find(theChains.begin(), theChains.end(), chain) == theChains.end()) theChains.push_back(chain);
   };
   for (const auto &task : tasks)
   {
      for (size_t at = task.text.find(": "); at != std::string::npos; at = task.text.find(": ", at + 2)) keep(task.text.substr(0, at));
      if (!task.done) keep(task.text);
   }

   std::vector<Task> ordered;
   for (const auto &task : tasks)
      if (!task.done && task.next > 0) ordered.push_back(task);
   std::stable_sort(ordered.begin(), ordered.end(), [](const Task &a, const Task &b) { return a.next < b.next; });
   theUpNext.clear();
   for (const auto &task : ordered)
   {
      const std::vector<std::string> tags = taskTags(task.text);
      theUpNext.append(QVariantMap {
          { "line", task.line },
          { "text", QString::fromStdString(task.text) },
          { "entry", QString::fromStdString(taskEntry(task.text)) },
          { "next", task.next },
          { "category", QString::fromStdString(tags.empty() ? std::string() : tags.front()) },
          { "section", QString::fromStdString(tags.size() < 2 ? std::string() : tags.back()) },
      });
   }

   theGroups.clear();
   for (const auto &group : groupTasks(tasks, nowWords))
   {
      QVariantList sections;
      for (const auto &section : group.sections)
      {
         QVariantList listed;
         for (const auto &task : section.tasks)
         {
            listed.append(QVariantMap {
                { "line", task.line },
                { "text", QString::fromStdString(task.text) },
                { "entry", QString::fromStdString(taskEntry(task.text)) },
                { "done", task.done },
                { "next", task.next },
            });
         }
         sections.append(QVariantMap {
             { "name", QString::fromStdString(section.name) },
             { "tags", QString::fromStdString(section.tags) },
             { "tasks", listed },
         });
      }
      theGroups.append(QVariantMap {
          { "category", QString::fromStdString(group.category) },
          { "now", group.now },
          { "sections", sections },
      });
   }
}

bool Planner::setDone(int line, bool done)
{
   const bool written = setTaskDone(theTasksPath, line, done);
   refresh();
   return written;
}

bool Planner::edit(int line, const QString &text)
{
   const bool written = editTask(theTasksPath, line, text.toStdString());
   refresh();
   return written;
}

bool Planner::add(const QString &text)
{
   const bool written = addTask(theTasksPath, text.toStdString());
   refresh();
   return written;
}

bool Planner::remove(int line)
{
   const bool written = removeTask(theTasksPath, line);
   refresh();
   return written;
}

bool Planner::move(int line, int to)
{
   const bool written = moveTask(theTasksPath, line, to);
   refresh();
   return written;
}

bool Planner::setNext(int line, bool next)
{
   const bool written = setTaskNext(theTasksPath, line, next);
   refresh();
   return written;
}

bool Planner::moveNext(int line, int to)
{
   const bool written = timelog::moveNext(theTasksPath, line, to);
   refresh();
   return written;
}

}  // namespace timelog
