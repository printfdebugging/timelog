// The calendar and the task list beside the timesheet, as plain lists for the panes that draw
// them. The files are read again whenever one of them changes, and the lists are worked out again
// every half minute, so the line at the current time and the category on top follow the clock.

#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>
#include <QtQmlIntegration>

#include <ctime>
#include <memory>
#include <string>
#include <vector>

#include "timelog/calendar.hpp"
#include "timelog/files.hpp"
#include "timelog/log.hpp"
#include "timelog/tasks.hpp"

namespace timelog
{

class Planner : public QObject
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the planner.")

   // The days on show, each a map with label ("WED 21"), weekday ("WEDNESDAY"), day ("21"), today,
   // allDay and events. An all-day event holds title and source. A timed event holds title, source,
   // past, and where it starts and how far it runs in rows, both in steps of five minutes, its lane
   // and how many lanes its run of overlapping events shares. A row is half an hour.
   Q_PROPERTY(QVariantList days READ days NOTIFY changed)
   // The hour the first row starts at, and how many rows there are.
   Q_PROPERTY(int firstHour READ firstHour NOTIFY changed)
   Q_PROPERTY(int rows READ rows NOTIFY changed)
   // Where the current time falls, in rows from the top, with the fraction of the row it is into.
   Q_PROPERTY(double nowRow READ nowRow NOTIFY changed)
   Q_PROPERTY(QString nowText READ nowText NOTIFY changed)
   // Each first tag a map with category, now, loose, its tasks that belong to no goal, and goals. A
   // goal holds line, text, entry, label, done, later, spent, the time logged on it, and tasks. A task holds line, text, entry, label and done. The label is
   // the tags between the first and the words, less those a task shares with its goal.
   //
   // The time logged on a goal is the time of the entries that are one of its tasks, from when the
   // goal was written up to when it was closed, or up to now.
   Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
   // The calendar files that could not be found, joined with commas, and empty where all were.
   Q_PROPERTY(QString missing READ missing NOTIFY changed)

   public:
   explicit Planner(QObject *parent = nullptr);

   // The files to read: tasks.txt among the files of the log, and the calendars, in the order
   // given, where an event's source is its place in that list. A calendar named by a whole path is
   // a file on this machine, and any other is one of the files of the log.
   void setFiles(std::shared_ptr<Files> files, const std::vector<std::string> &calendars);

   // The entries of the log, for the time spent on each goal.
   void setEntries(const std::vector<Entry> &entries);

   QVariantList days() const
   {
      return theDays;
   }
   int firstHour() const
   {
      return theFirstHour;
   }
   int rows() const
   {
      return theRows;
   }
   double nowRow() const
   {
      return theNowRow;
   }
   QString nowText() const
   {
      return theNowText;
   }
   QVariantList groups() const
   {
      return theGroups;
   }
   QString missing() const
   {
      return theMissing;
   }

   // Every chain the tasks open with, coarse to fine, and the whole of each open task, in the
   // order of the file and each once. "office: cool: review" gives "office", "office: cool" and
   // the task itself.
   const std::vector<std::string> &chains() const
   {
      return theChains;
   }

   // Reads whatever file has changed and works the lists out again.
   Q_INVOKABLE void refresh();

   Q_INVOKABLE bool setDone(int line, bool done);
   // A goal is closed with the time it was closed at.
   Q_INVOKABLE bool setGoalDone(int line, bool done);
   Q_INVOKABLE bool edit(int line, const QString &text);
   Q_INVOKABLE bool add(const QString &text, bool later);
   // A goal is written with the time it was written at.
   Q_INVOKABLE bool addGoal(const QString &text, bool later);
   Q_INVOKABLE bool setLater(int line, bool later);
   Q_INVOKABLE bool remove(int line);
   Q_INVOKABLE bool moveTask(int line, int anchor, bool after);
   Q_INVOKABLE bool moveGoal(int line, int to);

   signals:
   void changed();

   private:
   struct Source
   {
      std::string name;
      // What the file held when it was last read, so it is read into events again only when
      // that changes.
      std::string text;
      bool read = false;
      std::vector<CalendarEvent> events;
   };

   void layOutDays(std::time_t now);
   void layOutTasks(std::time_t now);

   std::vector<Source> theCalendars;
   std::shared_ptr<Files> theFiles;
   // The calendars named by a whole path, which are files of this machine whatever the log is.
   Folder theDisk { std::string() };
   std::vector<Entry> theEntries;
   std::vector<Occurrence> theOccurrences;
   std::vector<std::string> theChains;

   QVariantList theDays;
   QVariantList theGroups;
   int theFirstHour = 0;
   int theRows = 0;
   double theNowRow = 0;
   QString theNowText;
   QString theMissing;

   QTimer theClock;
};

}  // namespace timelog
