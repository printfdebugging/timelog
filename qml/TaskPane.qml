// The goals of tasks.txt that are for now, or those put off for later, as an outline, one row of text each: the first tag of a task is a heading,
// the goals of that tag stand under it, and the tasks of each goal are set in under the goal. The
// tasks that belong to no goal stand straight under the heading, ahead of the goals, among those for
// now only. A heading with nothing under it on this page is left out.
//
// The headings stand in alphabetical order, and each is folded until it is clicked open. Ticking a
// task marks it done in the file and logs it as an entry stamped now. Ticking a goal closes it and
// logs nothing. A task under any heading can be ticked or unticked, whichever is on top.
//
// A new task is typed in the field at the top as tags and a task, with the same completion the tag
// of an entry has, and goes to the end of the first open goal of its first tag on this page. A new goal is typed
// in the field under it and goes after the last goal of its first tag. The plus beside a heading
// starts the task field with its tags. A double click on a task or a goal opens its whole line for
// changing in place.
//
// A goal can be dragged up or down among the goals of its heading and takes its tasks with it. A
// task can be dragged anywhere under its heading, and belongs to the goal it lands under.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: pane

   required property Controller controller
   required property Planner planner
   // Whether the page holds the goals put off for later.
   property bool later: false

   // The rows as they were last laid out, as text, so a refresh that changes nothing leaves the
   // list where it was scrolled to and a task open for changing as it is.
   property string shown: ""
   // The first tags of the headings that are open, in lower case, each mapped to true.
   property var unfolded: ({})

   // A task was ticked, and here is the whole of it.
   signal ticked(string text)
   // A field is done with the keyboard.
   signal finished

   color: Ink.panel

   // One flat list of rows: a heading, the tasks under it with no goal, and each goal with its
   // tasks. The open tasks of a run stand ahead of the done ones.
   function layOut() {
      // Every row carries every field, so the parts of a row that are hidden for its kind still
      // have something to show.
      const blank = {
         kind: "",
         name: "",
         tags: "",
         folded: false,
         open: 0,
         depth: 0,
         line: 0,
         label: "",
         section: "",
         text: "",
         entry: "",
         done: false,
         goal: false,
         note: ""
      };
      const rows = [];
      const push = function (fields) {
         rows.push(Object.assign({}, blank, fields));
      };
      const pushTasks = function (tasks, depth, section) {
         const ordered = tasks.filter(task => !task.done).concat(tasks.filter(task => task.done));
         for (let at = 0; at < ordered.length; at++)
            push({
               kind: "task",
               depth: depth,
               line: ordered[at].line,
               label: ordered[at].label,
               section: section,
               text: ordered[at].text,
               entry: ordered[at].entry,
               done: ordered[at].done
            });
      };
      for (let groupAt = 0; groupAt < pane.planner.groups.length; groupAt++) {
         const group = pane.planner.groups[groupAt];
         const loose = pane.later ? [] : group.loose;
         const goals = group.goals.filter(goal => goal.later === pane.later);
         if (loose.length === 0 && goals.length === 0)
            continue;
         let open = loose.filter(task => !task.done).length;
         for (let goalAt = 0; goalAt < goals.length; goalAt++)
            open += goals[goalAt].tasks.filter(task => !task.done).length;
         const folded = !pane.unfolded[group.category.toLowerCase()];
         push({
            kind: "heading",
            name: group.category.length > 0 ? group.category : "untagged",
            tags: group.category,
            folded: folded,
            open: open
         });
         if (folded)
            continue;
         pushTasks(loose, 1, "tasks/" + groupAt);
         for (let goalAt = 0; goalAt < goals.length; goalAt++) {
            const goal = goals[goalAt];
            push({
               kind: "task",
               depth: 1,
               line: goal.line,
               label: goal.label,
               section: "goals/" + groupAt,
               text: goal.text,
               entry: goal.entry,
               done: goal.done,
               goal: true,
               note: goal.spent
            });
            pushTasks(goal.tasks, 2, "tasks/" + groupAt);
         }
      }
      const said = JSON.stringify(rows);
      if (said === pane.shown)
         return;
      pane.shown = said;
      list.show(rows);
   }

   function unfold(tags, open) {
      const unfolded = Object.assign({}, pane.unfolded);
      unfolded[tags.toLowerCase()] = open;
      pane.unfolded = unfolded;
      pane.layOut();
   }

   function add(field, goal) {
      const words = field.text.trim();
      // A new task opens the heading of its first tag, so it is in sight once it is written.
      const tagged = words.indexOf(": ");
      if (words.length > 0)
         pane.unfold(tagged < 0 ? "" : words.substring(0, tagged), true);
      if (words.length > 0 && goal)
         pane.planner.addGoal(words, pane.later);
      else if (words.length > 0)
         pane.planner.add(words, pane.later);
      field.text = "";
      pane.finished();
   }

   // Starts the field with the tags of a heading, so all that is left to type is the task.
   function addUnder(tags) {
      const start = tags.length > 0 ? tags + ": " : "";
      adder.took = start;
      adder.text = start;
      adder.take();
   }

   function edit(line, text) {
      pane.planner.edit(line, text);
      pane.finished();
   }

   function tick(text, goal) {
      if (!goal)
         pane.ticked(text);
   }

   function mark(line, done, goal) {
      if (goal)
         pane.planner.setGoalDone(line, done);
      else
         pane.planner.setDone(line, done);
   }

   Connections {
      target: pane.planner

      function onChanged() {
         pane.layOut();
      }
   }

   Component.onCompleted: pane.layOut()

   TagField {
      id: adder

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: parent.top
      anchors.margins: 16
      controller: pane.controller
      placeholderText: "+ tag: tag: task"
      // A taken chain is followed by ": ", so the task itself is typed straight after it.
      joiner: ": "

      onAccepted: pane.add(adder, false)
      onCancelled: {
         adder.text = "";
         pane.finished();
      }
   }

   TagField {
      id: goalAdder

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: adder.bottom
      anchors.leftMargin: 16
      anchors.rightMargin: 16
      anchors.topMargin: 8
      controller: pane.controller
      placeholderText: "+ tag: goal"
      joiner: ": "

      onAccepted: pane.add(goalAdder, true)
      onCancelled: {
         goalAdder.text = "";
         pane.finished();
      }
   }

   TaskList {
      id: list

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: goalAdder.bottom
      anchors.bottom: parent.bottom
      // The list reaches nearer the edges than the field above it, so the lit line stands out past
      // the text on both sides and the text lines up with the field.
      anchors.margins: 16
      anchors.leftMargin: 6
      anchors.rightMargin: 6
      freeTasks: true
      shelf: pane.later ? "now" : "later"

      onTicked: function (text, goal) {
         pane.tick(text, goal);
      }
      onMarked: function (line, done, goal) {
         pane.mark(line, done, goal);
      }
      onToggled: function (tags) {
         pane.unfold(tags, !pane.unfolded[tags.toLowerCase()]);
      }
      onStartTask: function (tags) {
         pane.addUnder(tags);
      }
      onEdited: function (line, text) {
         pane.edit(line, text);
      }
      onCancelled: pane.finished()
      onMoved: function (line, to) {
         pane.planner.moveGoal(line, to);
      }
      onPlaced: function (line, anchor, after) {
         pane.planner.moveTask(line, anchor, after);
      }
      onShelved: function (line) {
         pane.planner.setLater(line, !pane.later);
      }
      onRemoved: function (line) {
         pane.planner.remove(line);
      }
   }
}
