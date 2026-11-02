// The tasks of tasks.txt as an outline, one row of text each: the first tag of a task is a heading
// of the first level, its last tag a heading of the second set in under it, and the task itself an
// item of a list with a box to tick.
//
// A first tag that is the first word of an event going on now stands at the top. Otherwise a
// heading stands above another when its tasks, on average, stand higher in the file. Ticking a task
// marks it done in the file and logs it as an entry stamped now. A task under any heading can be
// ticked or unticked, whichever is on top.
//
// A new task is typed in the field at the top as tags and a task, with the same completion the tag
// of an entry has. The plus beside a heading starts the field with its tags. A double click on a
// task opens its whole line for changing in place.
//
// An open task can be dragged up or down among the open tasks of its own section, which writes the
// new order to the file. Under the outline stand the tasks in the order of what to do next, under
// a heading for each first tag and with the last tag in front of the task. The headings stand in
// the order of the outline. The tasks are dragged into a new order the same way.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: pane

   required property Controller controller
   required property Planner planner

   // The rows as they were last laid out, as text, so a refresh that changes nothing leaves the
   // list where it was scrolled to and a task open for changing as it is.
   property string shown: ""

   // A task was ticked, and here is the whole of it.
   signal ticked(string text)
   // A field is done with the keyboard.
   signal finished

   color: Ink.panel

   // One flat list of rows: a heading, the headings under it, and the tasks under each of those.
   function layOut() {
      // Every row carries every field, so the parts of a row that are hidden for its kind still
      // have something to show.
      const rows = [];
      const blank = {
         kind: "",
         name: "",
         tags: "",
         now: false,
         open: 0,
         depth: 0,
         line: 0,
         next: 0,
         label: "",
         section: "",
         text: "",
         entry: "",
         done: false
      };
      const push = function (fields) {
         rows.push(Object.assign({}, blank, fields));
      };
      for (let groupAt = 0; groupAt < pane.planner.groups.length; groupAt++) {
         const group = pane.planner.groups[groupAt];
         let open = 0;
         for (const section of group.sections)
            for (const task of section.tasks)
               open += task.done ? 0 : 1;
         push({
            kind: "heading",
            name: group.category.length > 0 ? group.category : "untagged",
            tags: group.category,
            now: group.now,
            open: open
         });
         for (let sectionAt = 0; sectionAt < group.sections.length; sectionAt++) {
            const section = group.sections[sectionAt];
            const under = section.name.length > 0;
            if (under)
               push({
                  kind: "section",
                  name: section.name,
                  tags: section.tags
               });
            for (const task of section.tasks)
               push({
                  kind: "task",
                  depth: under ? 2 : 1,
                  line: task.line,
                  next: task.next,
                  section: groupAt + "/" + sectionAt,
                  text: task.text,
                  entry: task.entry,
                  done: task.done
               });
         }
      }
      const under = {};
      for (const task of pane.planner.upNext) {
         const key = task.category.toLowerCase();
         if (!(key in under))
            under[key] = [];
         under[key].push(task);
      }
      const categories = [];
      for (const group of pane.planner.groups)
         if (group.category.toLowerCase() in under)
            categories.push(group.category.toLowerCase());
      const next = [];
      for (const key of categories) {
         const category = under[key][0].category;
         next.push(Object.assign({}, blank, {
            kind: "heading",
            name: category.length > 0 ? category : "untagged",
            tags: category
         }));
         for (const task of under[key])
            next.push(Object.assign({}, blank, {
               kind: "task",
               depth: 1,
               line: task.line,
               next: task.next,
               label: task.section,
               section: "next/" + key,
               text: task.text,
               entry: task.entry
            }));
      }
      const said = JSON.stringify([rows, next]);
      if (said === pane.shown)
         return;
      pane.shown = said;
      list.model = rows;
      upNext.model = next;
   }

   function add() {
      const words = adder.text.trim();
      if (words.length > 0)
         pane.planner.add(words);
      adder.text = "";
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

      onAccepted: pane.add()
      onCancelled: {
         adder.text = "";
         pane.finished();
      }
   }

   TaskList {
      id: list

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: adder.bottom
      anchors.bottom: rule.top
      // The list reaches nearer the edges than the field above it, so the lit line stands out past
      // the text on both sides and the text lines up with the field.
      anchors.margins: 16
      anchors.leftMargin: 6
      anchors.rightMargin: 6
      onTicked: function (text) {
         pane.ticked(text);
      }
      onMarked: function (line, done) {
         pane.planner.setDone(line, done);
      }
      onStartTask: function (tags) {
         pane.addUnder(tags);
      }
      onEdited: function (line, text) {
         pane.edit(line, text);
      }
      onCancelled: pane.finished()
      onMoved: function (line, to) {
         pane.planner.move(line, to);
      }
      onRemoved: function (line) {
         pane.planner.remove(line);
      }
      onQueued: function (line, next) {
         pane.planner.setNext(line, next);
      }
   }

   Rectangle {
      id: rule

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      anchors.bottomMargin: Math.round(pane.height * 0.4)
      height: 1
      color: Ink.edge
   }

   Text {
      id: nextHeading

      anchors.left: parent.left
      anchors.leftMargin: 16
      anchors.top: rule.bottom
      height: Ink.line + 12
      verticalAlignment: Text.AlignVCenter
      text: "up next"
      color: Ink.warn
      font.family: Ink.face
      font.pixelSize: Ink.size
      font.weight: Font.DemiBold
   }

   TaskList {
      id: upNext

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: nextHeading.bottom
      anchors.bottom: parent.bottom
      anchors.leftMargin: 6
      anchors.rightMargin: 6
      anchors.bottomMargin: 16
      onTicked: function (text) {
         pane.ticked(text);
      }
      onMarked: function (line, done) {
         pane.planner.setDone(line, done);
      }
      onStartTask: function (tags) {
         pane.addUnder(tags);
      }
      onEdited: function (line, text) {
         pane.edit(line, text);
      }
      onCancelled: pane.finished()
      onMoved: function (line, to) {
         pane.planner.moveNext(line, to);
      }
      // Up next only holds the order, so "rm" there takes the task out of the order and leaves it
      // in the file.
      onRemoved: function (line) {
         pane.planner.setNext(line, false);
      }
      onQueued: function (line, next) {
         pane.planner.setNext(line, next);
      }
   }

   Text {
      anchors.left: nextHeading.left
      anchors.top: nextHeading.bottom
      visible: upNext.count === 0
      text: "\"next\" at the end of a task puts it here"
      color: Ink.faint
      font.family: Ink.face
      font.pixelSize: Ink.small
   }
}
