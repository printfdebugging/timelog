// The log as a timesheet: a panel for each week, closed until it is opened, holding a section for
// each day and a row for each entry of that day.
//
// One cursor walks the whole page, because the rows are one list however they are drawn.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property SheetModel sheet: page.controller.sheet

   property int current: 0

   // The row whose words are open for changing, and -1 while none is.
   property int editing: -1

   // The page hands the keyboard back to the window when a field is done with it.
   signal keyboard

   // Everything the page can do, named once, so a key and the control printed with it cannot come
   // apart.
   function focusTag() {
      bar.take();
   }

   function activate(what) {
      switch (what) {
      case "write":
         page.focusTag();
         return true;
      case "open":
         page.sheet.toggle(page.current);
         return true;
      case "edit":
         return page.edit(page.current);
      case "reload":
         page.controller.reload();
         return true;
      }
      return false;
   }

   function pressed(key, modifiers) {
      switch (key) {
      case Qt.Key_A:
         return page.activate("write");
      case Qt.Key_E:
         return page.activate("edit");
      case Qt.Key_J:
      case Qt.Key_Down:
         page.step(1);
         return true;
      case Qt.Key_K:
      case Qt.Key_Up:
         page.step(-1);
         return true;
      case Qt.Key_G:
         if (modifiers & Qt.ShiftModifier)
            page.toBottom();
         else
            page.toTop();
         return true;
      case Qt.Key_Space:
      case Qt.Key_Return:
      case Qt.Key_Enter:
         return page.activate("open");
      case Qt.Key_R:
         return page.activate("reload");
      }
      return false;
   }

   // Only the words of an entry can be changed. The tag, the day and the hour are what the log
   // was written with, and nothing here rewrites them.
   function edit(at) {
      if (page.sheet.lineOf(at) === 0)
         return false;
      page.current = at;
      page.editing = at;
      return true;
   }

   function step(by) {
      page.current = Math.max(0, Math.min(rows.count - 1, page.current + by));
      rows.positionViewAtIndex(page.current, ListView.Contain);
   }

   function toTop() {
      page.current = 0;
      rows.positionViewAtBeginning();
   }

   function toBottom() {
      page.current = Math.max(0, rows.count - 1);
      rows.positionViewAtEnd();
   }

   EntryBar {
      id: bar

      anchors.top: parent.top
      anchors.left: parent.left
      anchors.right: parent.right
      controller: page.controller

      onSaved: page.keyboard()
      onDismissed: page.keyboard()
   }

   // The list stands in a scope of its own. A view hands the keyboard to the row it calls current
   // whenever its model is built again, and a scope with no focus of its own is where that stops,
   // so the page keeps the keys.
   FocusScope {
      anchors.top: bar.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom

      ListView {
      id: rows

      anchors.fill: parent
      anchors.leftMargin: 12
      anchors.rightMargin: 12
      anchors.topMargin: 8
      clip: true
      // The page keeps its own cursor, so the view has none. A view that has one hands the
      // keyboard to it every time the model is built again.
      currentIndex: -1
      keyNavigationEnabled: false
      onCountChanged: rows.currentIndex = -1
      model: page.sheet
      spacing: 0
      boundsBehavior: Flickable.StopAtBounds
      ScrollBar.vertical: ScrollBar {}

      delegate: Item {
         id: row

         required property int index
         required property int kind
         required property string title
         required property string tag
         required property string spent
         required property bool open
         required property int line

         readonly property bool isWeek: row.kind === 0
         readonly property bool isDay: row.kind === 1

         width: rows.width
         height: row.isWeek ? 44 : (row.isDay ? 30 : 24)

         // A week is a panel and a day is a strip inside it, so the two carry their own ground and
         // an entry is drawn straight on the page.
         Rectangle {
            anchors.fill: parent
            anchors.topMargin: row.isWeek ? 6 : 0
            anchors.bottomMargin: row.isWeek && !row.open ? 6 : 0
            color: row.isWeek ? Solarized.base02 : (row.isDay ? Solarized.base03 : "transparent")
            border.width: row.isDay ? 1 : 0
            border.color: Solarized.base02
            antialiasing: false
         }

         Rectangle {
            anchors.fill: parent
            color: Solarized.blue
            opacity: 0.16
            visible: page.current === row.index
         }

         // The mark a week opens and closes by, which says which way it is now.
         Text {
            visible: row.isWeek
            x: 14
            anchors.verticalCenter: parent.verticalCenter
            text: row.open ? "▾" : "▸"
            color: Solarized.base0
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         readonly property bool changing: page.editing === row.index

         onChangingChanged: {
            if (!row.changing)
               return;
            words.text = row.title;
            words.forceActiveFocus();
            words.selectAll();
         }

         Text {
            id: name

            visible: !row.isWeek && !row.changing
            x: row.isDay ? 16 : 34
            anchors.verticalCenter: parent.verticalCenter
            width: number.x - x - 12
            elide: Text.ElideRight
            textFormat: Text.StyledText
            text: {
               if (row.isDay)
                  return row.title;
               const words = row.title.length > 0 ? row.title : "—";
               if (row.tag.length === 0)
                  return words;
               return "<font color=\"" + Solarized.base01 + "\">" + row.tag + "</font>  " + words;
            }
            color: Solarized.base0
            font.family: Solarized.face
            font.pixelSize: Solarized.size
            font.bold: row.isDay
         }

         TextInput {
            id: words

            visible: row.changing
            x: name.x
            width: name.width
            anchors.verticalCenter: parent.verticalCenter
            clip: true
            maximumLength: 255
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size
            selectByMouse: true
            selectionColor: Solarized.blue

            Keys.onPressed: function (event) {
               if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                  page.controller.editDescription(row.line, words.text);
                  page.editing = -1;
                  page.keyboard();
                  event.accepted = true;
               } else if (event.key === Qt.Key_Escape) {
                  page.editing = -1;
                  page.keyboard();
                  event.accepted = true;
               }
            }
         }

         // A week names itself in the middle of its own panel, which is where a heading belongs
         // when the row is a heading and nothing else.
         Text {
            visible: row.isWeek
            anchors.centerIn: parent
            text: row.title
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size + 1
            font.bold: true
         }

         Text {
            id: number

            anchors.right: parent.right
            anchors.rightMargin: 40
            anchors.verticalCenter: parent.verticalCenter
            text: {
               if (row.isWeek)
                  return "Total time logged in: " + row.spent;
               if (row.isDay)
                  return "Total: " + row.spent;
               return row.spent;
            }
            color: row.isWeek || row.isDay ? Solarized.base1 : Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         MouseArea {
            anchors.fill: parent
            onClicked: {
               page.current = row.index;
               if (row.isWeek)
                  page.activate("open");
            }
         }

         // The pencil is drawn on every entry rather than on the one under the pointer, so no row
         // changes width as the pointer crosses it.
         Item {
            visible: row.kind === 2
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            width: 22
            height: parent.height

            Text {
               anchors.centerIn: parent
               text: "\u270e"
               color: pencil.containsMouse ? Solarized.base1 : Solarized.base01
               font.family: Solarized.face
               font.pixelSize: Solarized.size + 2
            }

            MouseArea {
               id: pencil

               anchors.fill: parent
               hoverEnabled: true
               onClicked: page.edit(row.index)
            }
         }
      }
   }
   }

   Text {
      anchors.centerIn: parent
      visible: rows.count === 0
      text: page.controller.error.length > 0 ? "" : "nothing logged yet"
      color: Solarized.base01
      font.family: Solarized.face
      font.pixelSize: Solarized.size
   }
}
