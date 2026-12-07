// The task list, as a plain list for the panes that draw it. The file is read again whenever it
// changes, and the list is worked out again every half minute, so the time spent on an open goal
// follows the clock.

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

   // Each first tag a map with category, loose, its tasks that belong to no goal, and goals. A
   // goal holds line, text, entry, label, done, later, spent, the time logged on it, and tasks. A task holds line, text, entry, label and done. The label is
   // the tags between the first and the words, less those a task shares with its goal.
   //
   // The time logged on a goal is the time of the entries that are one of its tasks, from when the
   // goal was written up to when it was closed, or up to now.
   Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)

   public:
   explicit Planner(QObject *parent = nullptr);

   // The files of the log, among which tasks.txt is read.
   void setFiles(std::shared_ptr<Files> files);

   // The entries of the log, for the time spent on each goal.
   void setEntries(const std::vector<Entry> &entries);

   QVariantList groups() const
   {
      return theGroups;
   }

   // The whole chain of tags of each task, in the order of the file and each once.
   // "office: cool: review" gives "office: cool" alone: the task itself is not part of it, and
   // the shorter chains it opens with are not listed for it.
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
   void layOutTasks(std::time_t now);

   std::shared_ptr<Files> theFiles;
   std::vector<Entry> theEntries;
   std::vector<std::string> theChains;

   QVariantList theGroups;

   QTimer theClock;
};

}  // namespace timelog
