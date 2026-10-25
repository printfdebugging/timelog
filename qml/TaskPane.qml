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
//
// An open task can be dragged up or down among the open tasks of its own section, which writes the
// new order to the file.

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

   // The row being dragged, the row it would land on now, and the first and last rows it may land
   // on. The rows are -1 while nothing is being dragged.
   property int dragFrom: -1
   property int dragTo: -1
   property int dragFirst: -1
   property int dragLast: -1
   // The dragged row has been let go and is coming to rest in its new place.
   property bool dropping: false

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
                  section: groupAt + "/" + sectionAt,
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

   // The open tasks of a section stand together at its top, so the rows a task may land on run
   // from the first open task of its section to the last.
   function startDrag(index) {
      const rows = list.model;
      const section = rows[index].section;
      let first = index;
      let last = index;
      while (first > 0 && rows[first - 1].section === section && !rows[first - 1].done)
         first -= 1;
      while (last < rows.length - 1 && rows[last + 1].section === section && !rows[last + 1].done)
         last += 1;
      pane.dragFirst = first;
      pane.dragLast = last;
      pane.dragFrom = index;
      pane.dragTo = index;
   }

   function endDrag() {
      const rows = list.model;
      const line = rows[pane.dragFrom].line;
      const to = rows[pane.dragTo].line;
      const moved = pane.dragTo !== pane.dragFrom;
      pane.dragFrom = -1;
      pane.dragTo = -1;
      pane.dropping = false;
      if (moved)
         pane.planner.move(line, to);
   }

   function drop() {
      pane.dropping = true;
      rest.start();
   }

   // The dragged row comes to rest in its new place before the file is written.
   Timer {
      id: rest

      interval: 160
      onTriggered: pane.endDrag()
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
      // The list stays put under a drag, so the pointer moves the task rather than the view.
      interactive: pane.dragFrom < 0
      ScrollBar.vertical: ScrollBar {}

      delegate: Rectangle {
         id: row

         required property var modelData
         required property int index

         readonly property bool heading: row.modelData.kind === "heading"
         readonly property bool section: row.modelData.kind === "section"
         readonly property bool task: row.modelData.kind === "task"
         readonly property bool changing: row.task && row.modelData.line === pane.editing
         readonly property bool lifted: pane.dragFrom === row.index
         // How far the pointer has moved up or down the list since the row was pressed.
         property real pull: 0
         // How far the row stands from its own place: the lifted row follows the pointer inside
         // its section, and the rows it has passed step aside by one row to make its room.
         readonly property real shift: {
            if (row.lifted && pane.dropping)
               return (pane.dragTo - row.index) * row.height;
            if (row.lifted)
               return Math.max(pane.dragFirst - row.index, Math.min(pane.dragLast - row.index, row.pull / row.height)) * row.height;
            if (pane.dragFrom < 0 || row.index < pane.dragFirst || row.index > pane.dragLast)
               return 0;
            if (row.index > pane.dragFrom && row.index <= pane.dragTo)
               return -row.height;
            if (row.index < pane.dragFrom && row.index >= pane.dragTo)
               return row.height;
            return 0;
         }
         readonly property int indent: 18
         // The room between the edge of the lit line and the text on it.
         readonly property int inset: 10

         width: list.width
         height: Ink.line
         z: row.lifted ? 2 : 0
         // The line under the pointer is lit, the way an editor lights its current line. The lit
         // line stays on the lifted row only while a task is being dragged.
         color: (hover.hovered && pane.dragFrom < 0) || row.lifted ? Ink.raised : "transparent"
         border.width: 1
         border.color: row.lifted && !pane.dropping ? Ink.lit : "transparent"

         Behavior on border.color {
            ColorAnimation {
               duration: 90
            }
         }

         transform: Translate {
            id: place

            y: row.shift

            Behavior on y {
               enabled: !row.lifted || pane.dropping
               NumberAnimation {
                  duration: row.lifted ? 160 : 140
                  easing.type: Easing.OutCubic
               }
            }
         }

         HoverHandler {
            id: hover
         }

         // A press anywhere on an open task that is not one of its controls can drag it. The
         // distance is measured in the list, because the row itself moves under the pointer.
         MouseArea {
            id: drag

            property real pressY: 0

            anchors.fill: parent
            enabled: row.task && !row.changing
            preventStealing: true
            cursorShape: row.lifted ? Qt.ClosedHandCursor : Qt.ArrowCursor

            onPressed: function (mouse) {
               drag.pressY = drag.mapToItem(list, mouse.x, mouse.y).y;
               row.pull = 0;
            }
            onPositionChanged: function (mouse) {
               if (row.modelData.done)
                  return;
               row.pull = drag.mapToItem(list, mouse.x, mouse.y).y - drag.pressY;
               if (pane.dragFrom < 0 && Math.abs(row.pull) >= Application.styleHints.startDragDistance)
                  pane.startDrag(row.index);
               if (row.lifted && !pane.dropping)
                  pane.dragTo = row.index + Math.round(row.shift / row.height);
            }
            onReleased: {
               if (row.lifted)
                  pane.drop();
            }
            onDoubleClicked: function (mouse) {
               if (mouse.x >= words.x)
                  pane.editing = row.modelData.line;
            }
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
         // taken off. The mark of an open task turns into a grip under the pointer.
         Text {
            id: grip

            readonly property bool movable: !row.modelData.done && (hover.hovered || row.lifted)

            visible: row.task
            x: row.inset + row.modelData.depth * row.indent
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: grip.movable ? "\u2261 " : "- "
            color: row.modelData.done ? Ink.edge : Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.size

            HoverHandler {
               enabled: !row.modelData.done
               cursorShape: Qt.OpenHandCursor
               margin: 8
            }
         }

         Text {
            id: box

            visible: row.task
            anchors.left: grip.right
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: row.modelData.done ? "[x]" : "[ ]"
            color: tick.containsMouse ? Ink.lit : (row.modelData.done ? Ink.edge : Ink.faint)
            font.family: Ink.face
            font.pixelSize: Ink.size

            MouseArea {
               id: tick

               anchors.fill: parent
               anchors.margins: -4
               hoverEnabled: true
               preventStealing: true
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
            opacity: hover.hovered && pane.dragFrom < 0 ? 1 : 0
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
               preventStealing: true
               cursorShape: Qt.PointingHandCursor
               onClicked: pane.planner.remove(row.modelData.line)
            }
         }
      }
   }
}
