// The rows of a task list, drawn as an outline: headings of two levels and the tasks under them,
// each task with a box to tick. An open task can be dragged up or down among the open tasks next to
// it that share its section, and the list says where it was dropped. An open task can be put in the
// order of what to do next, or taken out of it, from the mark at its end, where the list offers
// that order.

import QtQuick
import QtQuick.Controls
import Timelog

ListView {
   id: list

   // The line of the file that is open for changing, and 0 while none is.
   property int editing: 0
   // Whether the tasks carry the mark that puts them in the order of what to do next.
   property bool queueable: true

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
   // The box of the task on that line was ticked or unticked.
   signal marked(int line, bool done)
   // The plus beside a heading was pressed, with the tags of the heading.
   signal startTask(string tags)
   // A task was given new words, or the change was given up.
   signal edited(int line, string text)
   signal cancelled
   // An open task was dropped on the line of another.
   signal moved(int line, int to)
   // An open task was put in the order of what to do next, or taken out of it.
   signal queued(int line, bool next)
   // The "rm" at the end of a task was pressed.
   signal removed(int line)

   // A new model puts the view back at the top, so the place it was scrolled to is put back.
   function show(rows) {
      const scrolled = list.contentY;
      list.model = rows;
      list.contentY = scrolled;
      list.returnToBounds();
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
      list.dragFirst = first;
      list.dragLast = last;
      list.dragFrom = index;
      list.dragTo = index;
   }

   function endDrag() {
      const rows = list.model;
      const line = rows[list.dragFrom].line;
      const to = rows[list.dragTo].line;
      const moved = list.dragTo !== list.dragFrom;
      list.dragFrom = -1;
      list.dragTo = -1;
      list.dropping = false;
      if (moved)
         list.moved(line, to);
   }

   function drop() {
      list.dropping = true;
      rest.start();
   }

   // The dragged row comes to rest in its new place before the file is written.
   Timer {
      id: rest

      interval: 160
      onTriggered: list.endDrag()
   }

   clip: true
   boundsBehavior: Flickable.StopAtBounds
   // The list stays put under a drag, so the pointer moves the task rather than the view.
   interactive: list.dragFrom < 0
   ScrollBar.vertical: ScrollBar {}

   delegate: Rectangle {
      id: row

      required property var modelData
      required property int index

      readonly property bool heading: row.modelData.kind === "heading"
      readonly property bool section: row.modelData.kind === "section"
      readonly property bool task: row.modelData.kind === "task"
      readonly property bool changing: row.task && row.modelData.line === list.editing
      readonly property bool lifted: list.dragFrom === row.index
      // How far the pointer has moved up or down the list since the row was pressed.
      property real pull: 0
      // How far the row stands from its own place: the lifted row follows the pointer inside
      // its section, and the rows it has passed step aside by one row to make its room.
      readonly property real shift: {
         if (row.lifted && list.dropping)
            return (list.dragTo - row.index) * row.height;
         if (row.lifted)
            return Math.max(list.dragFirst - row.index, Math.min(list.dragLast - row.index, row.pull / row.height)) * row.height;
         if (list.dragFrom < 0 || row.index < list.dragFirst || row.index > list.dragLast)
            return 0;
         if (row.index > list.dragFrom && row.index <= list.dragTo)
            return -row.height;
         if (row.index < list.dragFrom && row.index >= list.dragTo)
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
      color: (hover.hovered && list.dragFrom < 0) || row.lifted ? Ink.raised : "transparent"
      border.width: 1
      border.color: row.lifted && !list.dropping ? Ink.lit : "transparent"

      Behavior on border.color {
         ColorAnimation {
            duration: 90
         }
      }

      transform: Translate {
         id: place

         y: row.shift

         Behavior on y {
            enabled: !row.lifted || list.dropping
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
            if (list.dragFrom < 0 && Math.abs(row.pull) >= Application.styleHints.startDragDistance)
               list.startDrag(row.index);
            if (row.lifted && !list.dropping)
               list.dragTo = row.index + Math.round(row.shift / row.height);
         }
         onReleased: {
            if (row.lifted)
               list.drop();
         }
         onDoubleClicked: function (mouse) {
            if (mouse.x >= words.x)
               list.editing = row.modelData.line;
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
               onClicked: list.startTask(row.modelData.tags)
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
               // Each write lays the list out again, which takes this row and its names away,
               // so everything the two signals need is held here first.
               const view = list;
               const line = row.modelData.line;
               const text = row.modelData.text;
               const done = !row.modelData.done;
               if (done)
                  view.ticked(text);
               view.marked(line, done);
            }
         }
      }

      // The last tag of a task, on a list that does not stand under the headings of that tag.
      Text {
         id: category

         visible: row.task && row.modelData.label.length > 0
         anchors.left: box.right
         anchors.leftMargin: 10
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         text: row.modelData.label + ":"
         color: Ink.level2
         font.family: Ink.face
         font.pixelSize: Ink.size
      }

      Text {
         visible: row.task && !row.changing
         anchors.left: category.visible ? category.right : box.right
         anchors.leftMargin: 10
         anchors.right: queue.left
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
               list.editing = 0;
               list.edited(row.modelData.line, words.text);
               event.accepted = true;
            } else if (event.key === Qt.Key_Escape) {
               list.editing = 0;
               list.cancelled();
               event.accepted = true;
            }
         }
      }

      // The place of a task in the order of what to do next, which takes it out of the order,
      // and under the pointer on a task outside it, the mark that puts it at the end.
      Text {
         id: queue

         readonly property bool inOrder: row.modelData.next > 0

         visible: row.task && !row.modelData.done && !row.changing && list.queueable
         opacity: queue.inOrder || (hover.hovered && list.dragFrom < 0) ? 1 : 0
         anchors.right: remove.left
         anchors.rightMargin: 14
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         text: queue.inOrder ? "#" + row.modelData.next : "next"
         color: order.containsMouse ? Ink.lit : (queue.inOrder ? Ink.warn : Ink.faint)
         font.family: Ink.face
         font.pixelSize: Ink.small

         MouseArea {
            id: order

            anchors.fill: parent
            anchors.margins: -4
            hoverEnabled: true
            preventStealing: true
            cursorShape: Qt.PointingHandCursor
            onClicked: list.queued(row.modelData.line, !queue.inOrder)
         }
      }

      // Taking a task away, offered under the pointer only.
      Text {
         id: remove

         visible: row.task && !row.changing
         opacity: hover.hovered && list.dragFrom < 0 ? 1 : 0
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
            onClicked: list.removed(row.modelData.line)
         }
      }
   }
}
