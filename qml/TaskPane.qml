// The tasks of tasks.txt as an outline, one row of text each: the first tag of a task is a heading
// of the first level, its last tag a heading of the second set in under it, and the task itself an
// item of a list with a box to tick.
//
// A first tag that is the first word of an event going on now stands at the top. Otherwise a
// heading stands above another when its tasks, on average, stand higher in the file. Ticking a task
// marks it done in the file and hands it to the row that writes an entry, so what was done is
// logged straight after. A task under any heading can be ticked or unticked, whichever is on top.
//
// A new task is typed in the field at the top as tags and a task, with the same completion the tag
// of an entry has. The plus beside a heading starts the field with its tags. A double click on a
// task opens its whole line for changing in place.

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

   // The line of tasks.txt that is open for changing, and 0 while none is.
   property int editing: 0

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
         text: "",
         entry: "",
         done: false
      };
      const push = function (fields) {
         rows.push(Object.assign({}, blank, fields));
      };
      for (const group of pane.planner.groups) {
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
         for (const section of group.sections) {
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
                  text: task.text,
                  entry: task.entry,
                  done: task.done
               });
         }
      }
      const said = JSON.stringify(rows);
      if (said === pane.shown)
         return;
      pane.shown = said;
      list.model = rows;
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
      pane.editing = 0;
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

   ListView {
      id: list

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: adder.bottom
      anchors.bottom: parent.bottom
      // The list reaches nearer the edges than the field above it, so the lit line stands out past
      // the text on both sides and the text lines up with the field.
      anchors.margins: 16
      anchors.leftMargin: 6
      anchors.rightMargin: 6
      clip: true
      boundsBehavior: Flickable.StopAtBounds
      ScrollBar.vertical: ScrollBar {}

      delegate: Rectangle {
         id: row

         required property var modelData
         required property int index

         readonly property bool heading: row.modelData.kind === "heading"
         readonly property bool section: row.modelData.kind === "section"
         readonly property bool task: row.modelData.kind === "task"
         readonly property bool changing: row.task && row.modelData.line === pane.editing
         readonly property int indent: 18
         // The room between the edge of the lit line and the text on it.
         readonly property int inset: 10

         width: list.width
         height: Ink.line
         // The line under the pointer is lit, the way an editor lights its current line.
         color: hover.hovered ? Ink.raised : "transparent"

         HoverHandler {
            id: hover
         }

         // A heading: the bullet of its level, its name, a mark when it is the one for now, how
         // many tasks are left under it, and the plus that starts a task under it.
         Text {
            visible: row.heading || row.section
            x: row.inset + (row.section ? row.indent : 0)
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: (row.heading ? "◉ " : "○ ") + row.modelData.name
            color: row.heading ? Ink.level1 : Ink.level2
            font.family: Ink.face
            font.pixelSize: Ink.size
            font.weight: Font.DemiBold

            Text {
               anchors.left: parent.right
               anchors.leftMargin: 12
               height: parent.height
               verticalAlignment: Text.AlignVCenter
               visible: row.modelData.now
               text: "<- now"
               color: Ink.warn
               font.family: Ink.face
               font.pixelSize: Ink.small
            }
         }

         Row {
            visible: row.heading || row.section
            anchors.right: parent.right
            anchors.rightMargin: row.inset
            height: parent.height
            spacing: 14

            Text {
               height: parent.height
               verticalAlignment: Text.AlignVCenter
               text: row.heading && row.modelData.open > 0 ? row.modelData.open : ""
               color: Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.small
            }

            Text {
               height: parent.height
               width: 18
               horizontalAlignment: Text.AlignHCenter
               verticalAlignment: Text.AlignVCenter
               text: "+"
               color: plus.containsMouse ? Ink.lit : Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.size + 2

               MouseArea {
                  id: plus

                  anchors.fill: parent
                  anchors.margins: -6
                  hoverEnabled: true
                  cursorShape: Qt.PointingHandCursor
                  onClicked: pane.addUnder(row.modelData.tags)
               }
            }
         }

         // A task: an item of a list with a box that ticks it, and what it says with its tags
         // taken off.
         Text {
            id: box

            visible: row.task
            x: row.inset + row.modelData.depth * row.indent
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: row.modelData.done ? "- [x]" : "- [ ]"
            color: tick.containsMouse ? Ink.lit : (row.modelData.done ? Ink.edge : Ink.faint)
            font.family: Ink.face
            font.pixelSize: Ink.size

            MouseArea {
               id: tick

               anchors.fill: parent
               anchors.margins: -4
               hoverEnabled: true
               cursorShape: Qt.PointingHandCursor
               onClicked: {
                  const line = row.modelData.line;
                  const text = row.modelData.text;
                  const done = !row.modelData.done;
                  // Writing the file lays the list out again, which takes this row away, so the
                  // task is handed on before the write rather than after it.
                  if (done)
                     pane.ticked(text);
                  pane.planner.setDone(line, done);
               }
            }
         }

         Text {
            visible: row.task && !row.changing
            anchors.left: box.right
            anchors.leftMargin: 10
            anchors.right: remove.left
            anchors.rightMargin: 12
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
            text: row.modelData.entry
            color: row.modelData.done ? Ink.edge : Ink.text
            font.family: Ink.face
            font.pixelSize: Ink.size
            font.strikeout: row.modelData.done

            MouseArea {
               anchors.fill: parent
               onDoubleClicked: pane.editing = row.modelData.line
            }
         }

         // The whole line of the task, tags and all, open for changing. Return writes it back to
         // the same line of the file and escape leaves the line as it was.
         TextField {
            id: words

            visible: row.changing
            anchors.left: box.right
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: row.inset
            anchors.verticalCenter: parent.verticalCenter
            height: Ink.line
            font.family: Ink.face
            font.pixelSize: Ink.size
            background: Underline {
               focused: words.activeFocus
            }

            onVisibleChanged: {
               if (!words.visible)
                  return;
               words.text = row.modelData.text;
               words.forceActiveFocus();
               words.cursorPosition = words.text.length;
            }

            Keys.onPressed: function (event) {
               if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                  pane.edit(row.modelData.line, words.text);
                  event.accepted = true;
               } else if (event.key === Qt.Key_Escape) {
                  pane.editing = 0;
                  pane.finished();
                  event.accepted = true;
               }
            }
         }

         // Taking a task out of the file, offered under the pointer only.
         Text {
            id: remove

            visible: row.task && !row.changing
            opacity: hover.hovered ? 1 : 0
            anchors.right: parent.right
            anchors.rightMargin: row.inset
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: "rm"
            color: drop.containsMouse ? Ink.bad : Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small

            MouseArea {
               id: drop

               anchors.fill: parent
               anchors.margins: -4
               hoverEnabled: true
               cursorShape: Qt.PointingHandCursor
               onClicked: pane.planner.remove(row.modelData.line)
            }
         }
      }
   }
}
