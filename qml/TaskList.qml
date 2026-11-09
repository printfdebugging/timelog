// The rows of a task list, drawn as an outline: headings and the tasks and goals under them, each
// with a box to tick. An open task can be dragged up or down among the open tasks next to it that
// share its section, and the list says where it was dropped. The rows set in deeper under a task
// belong to it and move with it. Where the list lets tasks go free, a task can instead be dropped
// anywhere under its heading, after a goal or after an open task, and the list says which line it
// went next to.

import QtQuick
import QtQuick.Controls
import Timelog

ListView {
   id: list

   // The row that is open for changing, and -1 while none is.
   property int editing: -1
   // Whether a task that is not a goal can be dropped anywhere under its heading.
   property bool freeTasks: false
   // The word on the button before the "rm" of a goal, which moves the goal to the other page.
   property string shelf: ""

   // Under a drag, the first row of each task that may be moved, in the order they stand, and how
   // many rows each one carries with it, itself included. The task being dragged and the place it
   // would land on now count in that list, and are -1 while nothing is being dragged.
   property var dragRows: []
   property var dragSizes: []
   property int dragFrom: -1
   property int dragTo: -1
   // For a task let go free, the places it may land on, and empty for any other drag.
   property var dragPlaces: []
   // How far the pointer has moved up or down the list since the dragged row was pressed.
   property real dragPull: 0
   // The dragged row has been let go and is coming to rest in its new place.
   property bool dropping: false

   // A task was ticked, and here is the whole of it.
   signal ticked(string text, bool goal)
   // The box of the task on that line was ticked or unticked.
   signal marked(int line, bool done, bool goal)
   // A heading was clicked, to fold it or open it, with the tags of the heading.
   signal toggled(string tags)
   // The plus beside a heading was pressed, with the tags of the heading.
   signal startTask(string tags)
   // A task was given new words, or the change was given up.
   signal edited(int line, string text, bool goal)
   signal cancelled
   // An open task was dropped on the line of another.
   signal moved(int line, int to, bool goal)
   // A task let go free was dropped just after, or just before, the line given.
   signal placed(int line, int anchor, bool after)
   // The button before the "rm" of a goal was pressed.
   signal shelved(int line)
   // The "rm" at the end of a task was pressed.
   signal removed(int line, bool goal)

   // A new model puts the view back at the top, so the place it was scrolled to is put back.
   function show(rows) {
      const scrolled = list.contentY;
      list.model = rows;
      list.contentY = scrolled;
      list.returnToBounds();
   }

   // The open tasks of a section stand together, each followed by the rows set in deeper under it,
   // so the run a task may move in reaches from the first open task of its section to the last.
   function startDrag(index) {
      const rows = list.model;
      if (list.freeTasks && !rows[index].goal) {
         list.startFreeDrag(index);
         return;
      }
      const section = rows[index].section;
      const depth = rows[index].depth;
      // A done goal does not move, but the open ones may pass it.
      const member = at => rows[at].kind === "task" && rows[at].section === section && (!rows[at].done || rows[at].goal);
      const under = at => rows[at].kind === "task" && rows[at].depth > depth;
      let first = index;
      while (first > 0 && (member(first - 1) || under(first - 1)))
         first -= 1;
      while (!member(first))
         first += 1;
      const starts = [];
      let end = first;
      while (end < rows.length && (member(end) || under(end))) {
         if (member(end))
            starts.push(end);
         end += 1;
      }
      const sizes = [];
      for (let at = 0; at < starts.length; at++)
         sizes.push((at + 1 < starts.length ? starts[at + 1] : end) - starts[at]);
      list.dragRows = starts;
      list.dragSizes = sizes;
      list.dragPull = 0;
      list.dragFrom = starts.indexOf(index);
      list.dragTo = list.dragFrom;
   }

   // Every row under the heading is a run of one, and the task may land straight under the
   // heading, after a goal, or after an open task.
   function startFreeDrag(index) {
      const rows = list.model;
      let first = index;
      while (first > 0 && rows[first - 1].kind !== "heading")
         first -= 1;
      let end = index + 1;
      while (end < rows.length && rows[end].kind !== "heading")
         end += 1;
      const starts = [];
      const sizes = [];
      for (let at = first; at < end; at++) {
         starts.push(at);
         sizes.push(1);
      }
      const from = index - first;
      const places = [];
      for (let place = 0; place < starts.length; place++) {
         const above = place === 0 ? -1 : starts[place - 1 < from ? place - 1 : place];
         if (place === from || above < 0 || rows[above].goal || !rows[above].done)
            places.push(place);
      }
      list.dragRows = starts;
      list.dragSizes = sizes;
      list.dragPlaces = places;
      list.dragPull = 0;
      list.dragFrom = from;
      list.dragTo = from;
   }

   // Which moving task a row belongs to, and -1 for a row outside the run.
   function blockOf(index) {
      const starts = list.dragRows;
      if (list.dragFrom < 0 || index < starts[0])
         return -1;
      for (let at = starts.length - 1; at >= 0; at--)
         if (index >= starts[at])
            return index < starts[at] + list.dragSizes[at] ? at : -1;
      return -1;
   }

   // How many rows down from the top of the run the task would start, were the dragged one put in
   // the place given.
   function topWith(block, place) {
      const order = [];
      for (let at = 0; at < list.dragRows.length; at++)
         if (at !== list.dragFrom)
            order.push(at);
      order.splice(place, 0, list.dragFrom);
      let top = 0;
      for (let at = 0; at < order.length; at++) {
         if (order[at] === block)
            return top;
         top += list.dragSizes[order[at]];
      }
      return top;
   }

   // How many rows a row stands from its own place: the dragged task follows the pointer inside
   // the run, and the tasks it has passed step aside to make its room.
   function shiftOf(index) {
      const block = list.blockOf(index);
      if (block < 0)
         return 0;
      const ownTop = list.dragRows[block] - list.dragRows[0];
      if (block === list.dragFrom && !list.dropping) {
         const total = list.dragRows[list.dragRows.length - 1] + list.dragSizes[list.dragSizes.length - 1] - list.dragRows[0];
         const pulled = list.dragPull / Ink.line;
         return Math.max(-ownTop, Math.min(total - list.dragSizes[block] - ownTop, pulled));
      }
      return list.topWith(block, list.dragTo) - ownTop;
   }

   // The place whose start lies nearest to where the dragged task stands now.
   function follow() {
      const ownTop = list.dragRows[list.dragFrom] - list.dragRows[0];
      const standing = ownTop + list.shiftOf(list.dragRows[list.dragFrom]);
      let best = list.dragFrom;
      for (let place = 0; place < list.dragRows.length; place++)
         if ((list.dragPlaces.length === 0 || list.dragPlaces.indexOf(place) >= 0) && Math.abs(list.topWith(list.dragFrom, place) - standing) < Math.abs(list.topWith(list.dragFrom, best) - standing))
            best = place;
      list.dragTo = best;
   }

   function endDrag() {
      const rows = list.model;
      const from = list.dragFrom;
      const place = list.dragTo;
      const one = rows[list.dragRows[from]];
      const free = list.dragPlaces.length > 0;
      // The row the task lands after, or before where it lands at the very top.
      const after = place > 0;
      const anchor = rows[list.dragRows[after ? (place - 1 < from ? place - 1 : place) : (from === 0 ? 1 : 0)]];
      const to = rows[list.dragRows[place]].line;
      list.dragFrom = -1;
      list.dragTo = -1;
      list.dragRows = [];
      list.dragSizes = [];
      list.dragPlaces = [];
      list.dropping = false;
      if (place === from)
         return;
      if (free)
         list.placed(one.line, anchor.line, after);
      else
         list.moved(one.line, to, one.goal);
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

   FontMetrics {
      id: glyph

      font.family: Ink.face
      font.pixelSize: Ink.size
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
      readonly property bool changing: row.task && row.index === list.editing
      // The row is the dragged task, or one of the rows it carries.
      readonly property bool lifted: list.dragFrom >= 0 && list.blockOf(row.index) === list.dragFrom
      readonly property real shift: list.shiftOf(row.index) * row.height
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
      border.color: row.lifted && !list.dropping && list.dragRows[list.dragFrom] === row.index ? Ink.lit : "transparent"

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
         }
         onPositionChanged: function (mouse) {
            if (row.modelData.done)
               return;
            const pull = drag.mapToItem(list, mouse.x, mouse.y).y - drag.pressY;
            if (list.dragFrom < 0 && Math.abs(pull) >= Application.styleHints.startDragDistance)
               list.startDrag(row.index);
            if (list.dragFrom >= 0 && list.dragRows[list.dragFrom] === row.index && !list.dropping) {
               list.dragPull = pull;
               list.follow();
            }
         }
         onReleased: {
            if (list.dragFrom >= 0 && list.dragRows[list.dragFrom] === row.index)
               list.drop();
         }
         onDoubleClicked: function (mouse) {
            if (mouse.x >= words.x)
               list.editing = row.index;
         }
      }

      MouseArea {
         anchors.fill: parent
         enabled: row.heading
         cursorShape: Qt.PointingHandCursor
         onClicked: list.toggled(row.modelData.tags)
      }

      // A heading: the bullet of its level, its name, how many tasks are left under it, and the
      // plus that starts a task under it. A folded heading ends in three dots, the way a folded
      // week does on the timesheet.
      Text {
         visible: row.heading || row.section
         x: row.inset + (row.section ? row.indent : 0)
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         textFormat: Text.PlainText
         text: (row.heading ? "◉ " : "○ ") + row.modelData.name + (row.modelData.folded ? " ..." : "")
         color: row.heading ? Ink.level1 : Ink.level2
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.weight: Font.DemiBold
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
         // A row set in under a task starts three characters further in, so its mark stands under
         // the space inside the box of the task above.
         x: row.inset + (row.modelData.depth > 0 ? row.indent : 0) + Math.max(0, row.modelData.depth - 1) * 3 * glyph.advanceWidth("-")
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         text: grip.movable ? "\u2261 " : "- "
         color: row.modelData.done ? Ink.edge : Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.weight: row.modelData.goal ? Font.DemiBold : Font.Normal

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
         font.weight: row.modelData.goal ? Font.DemiBold : Font.Normal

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
               const goal = row.modelData.goal;
               if (done)
                  view.ticked(text, goal);
               view.marked(line, done, goal);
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
         textFormat: Text.PlainText
         // The space that ends the tag is a no-break space, so the strike-out runs on to the entry.
         text: row.modelData.label + ":\u00a0"
         color: row.modelData.done ? Ink.edge : Ink.tag
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.strikeout: row.modelData.done
         font.weight: row.modelData.goal ? Font.DemiBold : Font.Normal
      }

      Text {
         visible: row.task && !row.changing
         anchors.left: category.visible ? category.right : box.right
         anchors.leftMargin: category.visible ? 0 : 10
         anchors.right: note.left
         anchors.rightMargin: 12
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         elide: Text.ElideRight
         textFormat: Text.PlainText
         text: row.modelData.entry
         color: row.modelData.done ? Ink.edge : Ink.text
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.strikeout: row.modelData.done
         font.weight: row.modelData.goal ? Font.DemiBold : Font.Normal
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
               list.editing = -1;
               list.edited(row.modelData.line, words.text, row.modelData.goal);
               event.accepted = true;
            } else if (event.key === Qt.Key_Escape) {
               list.editing = -1;
               list.cancelled();
               event.accepted = true;
            }
         }
      }

      // A word or two about the task, such as the time spent on a goal.
      Text {
         id: note

         visible: row.task && !row.changing
         anchors.right: shelve.left
         anchors.rightMargin: 14
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         textFormat: Text.PlainText
         text: row.modelData.note
         color: row.modelData.done ? Ink.edge : Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.small
      }

      // Moving a goal to the other page, offered under the pointer only. It has no text on a task,
      // so it takes no room there.
      Text {
         id: shelve

         visible: row.task && !row.changing
         opacity: hover.hovered && list.dragFrom < 0 ? 1 : 0
         anchors.right: remove.left
         anchors.rightMargin: text.length > 0 ? 14 : 0
         height: parent.height
         verticalAlignment: Text.AlignVCenter
         text: row.modelData.goal ? list.shelf : ""
         color: shelveAsked.containsMouse ? Ink.bright : Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.small

         MouseArea {
            id: shelveAsked

            anchors.fill: parent
            anchors.margins: -4
            enabled: shelve.text.length > 0
            hoverEnabled: true
            preventStealing: true
            cursorShape: Qt.PointingHandCursor
            onClicked: list.shelved(row.modelData.line)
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
            onClicked: list.removed(row.modelData.line, row.modelData.goal)
         }
      }
   }
}
