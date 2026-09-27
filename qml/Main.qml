// The window. One question, asked once a day: did enough of what mattered actually happen.

import QtQuick
import QtQuick.Controls
import Timelog

ApplicationWindow {
   id: window

   property alias controller: day.controller

   // Zero is the day, one the breakdown, two the chart, three the report.
   property int page: 0

   function pageInView() {
      return [day, where, chart, report][window.page];
   }
   // Set by the first press of g, so that the second one takes the cursor to the top.
   property bool pendingGo: false

   width: 1060
   height: 780
   visible: true
   title: "timelog"
   color: Solarized.base03

   // The style paints its own background over the window colour, so the dark page is set here
   // rather than left to the style's light one.
   background: Rectangle {
      color: Solarized.base03
   }

   Controller {
      id: log
   }

   header: Rectangle {
      height: 38
      color: Solarized.base03

      Rectangle {
         anchors.bottom: parent.bottom
         width: parent.width
         height: 1
         color: Solarized.base02
      }

      Row {
         anchors.left: parent.left
         anchors.leftMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         spacing: 14

         Text {
            text: " TIMELOG "
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size
            font.bold: true

            Rectangle {
               anchors.fill: parent
               color: Solarized.base02
               z: -1
            }
         }

         Text {
            text: log.date
            color: Solarized.blue
            font.family: Solarized.face
            font.pixelSize: Solarized.size
            font.bold: true
         }

         Text {
            text: log.loggedText + " logged   " + log.owedText + " owed"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }
      }

      Pills {
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         names: ["day", "where", "chart", "report"]
         keys: ["1", "2", "3", "4"]
         shown: window.page
         onPicked: function (at) {
            window.page = at;
         }
      }
   }

   StackLayoutLike {
      id: body

      anchors.fill: parent
      anchors.bottomMargin: bar.height
      shown: window.page

      DayView {
         id: day

         controller: log
      }

      WhereView {
         id: where

         controller: log
      }

      ChartView {
         id: chart

         controller: log
      }

      ReportView {
         id: report

         controller: log
      }
   }

   EntryField {
      id: field

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: bar.top
      anchors.margins: 8
      chains: log.chains

      property int editing: 0

      onAccepted: function (text) {
         if (editing > 0)
            log.editEntry(editing, text);
         else
            log.addEntry(text);
         editing = 0;
         keys.forceActiveFocus();
      }

      onCancelled: {
         editing = 0;
         keys.forceActiveFocus();
      }
   }

   // The page behind goes quiet while a file is open over it, so the panel reads as the thing in
   // hand rather than as a window laid on a working page.
   Rectangle {
      anchors.fill: parent
      color: Solarized.base03
      opacity: 0.93
      visible: editor.visible

      MouseArea {
         anchors.fill: parent
      }
   }

   FilePanel {
      id: editor

      anchors.fill: parent
      anchors.topMargin: 8
      anchors.bottomMargin: bar.height + 8
      anchors.leftMargin: 40
      anchors.rightMargin: 40
      controller: log

      onClosed: keys.forceActiveFocus()
   }

   Rectangle {
      id: bar

      anchors.bottom: parent.bottom
      width: parent.width
      height: 26
      color: Solarized.base03

      Rectangle {
         width: parent.width
         height: 1
         color: Solarized.base02
      }

      Text {
         id: keyList

         anchors.left: parent.left
         anchors.leftMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         text: {
            if (log.error.length > 0)
               return log.error;
            if (window.page === 0)
               return "a add   return edit   x remove   p prev   n next   t today   r reload   e config   E plan   q quit";
            if (window.page === 3)
               return "a add   e config   E plan   q quit";
            if (window.page === 2)
               return "p prev   n next   t today   r reload   e config   E plan   q quit";
            return "a add   e config   E plan   q quit";
         }
         color: log.error.length > 0 ? Solarized.red : Solarized.base01
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
      }

      Text {
         // A long path is cut in the middle rather than allowed to run over the keys, which keeps
         // the start of the directory and the name of it both readable.
         anchors.left: keyList.right
         anchors.leftMargin: 24
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         horizontalAlignment: Text.AlignRight
         elide: Text.ElideMiddle
         text: log.directory
         color: Solarized.base01
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
      }
   }

   // Keyboard first: every key below reaches its action in one press, and the mouse is a second
   // way in rather than the only one.
   Item {
      id: keys

      anchors.fill: parent
      focus: !field.visible && !editor.visible

      // A control on one of the pages may take the keyboard when it is clicked. The page takes it
      // back as soon as the view changes, so a key is never swallowed by something left focused.
      Connections {
         target: window

         function onPageChanged() {
            if (!field.visible)
               keys.forceActiveFocus();
         }
      }

      Keys.onPressed: function (event) {
         const go = window.pendingGo;
         window.pendingGo = false;
         event.accepted = true;

         const here = window.pageInView();
         if (here && here.pressed && here.pressed(event.key, event.modifiers))
            return;

         switch (event.key) {
         case Qt.Key_J:
         case Qt.Key_Down:
            day.step(1);
            break;
         case Qt.Key_K:
         case Qt.Key_Up:
            day.step(-1);
            break;
         case Qt.Key_G:
            if (event.modifiers & Qt.ShiftModifier)
               day.toBottom();
            else if (go)
               day.toTop();
            else
               window.pendingGo = true;
            break;
         case Qt.Key_1:
         case Qt.Key_D:
            window.page = 0;
            break;
         case Qt.Key_2:
            window.page = 1;
            break;
         case Qt.Key_3:
            window.page = 2;
            break;
         case Qt.Key_4:
            window.page = 3;
            break;
         case Qt.Key_P:
            log.stepDay(-1);
            break;
         case Qt.Key_N:
            log.stepDay(1);
            break;
         case Qt.Key_T:
         case Qt.Key_Period:
            log.goToday();
            break;
         case Qt.Key_R:
            // A small r reads the files again, as it does everywhere. A capital one opens the
            // report, since the small one was already taken when the page arrived.
            if (event.modifiers & Qt.ShiftModifier)
               window.page = 3;
            else
               log.reload();
            break;
         case Qt.Key_E:
            // A small e opens the configuration and a capital one the task list, which is the
            // same pairing the report already uses for its own capital.
            editor.begin(event.modifiers & Qt.ShiftModifier ? "tasks.txt" : "config.toml");
            break;
         case Qt.Key_A:
            field.editing = 0;
            field.begin(day.currentBox >= 0 ? log.startOf(day.currentBox) : "", "entry");
            break;
         case Qt.Key_Return:
         case Qt.Key_Enter:
            if (day.currentLine > 0) {
               field.editing = day.currentLine;
               field.begin(day.currentText, "edit");
            }
            break;
         case Qt.Key_X:
            if (day.currentLine > 0)
               log.removeEntry(day.currentLine);
            break;
         case Qt.Key_Q:
            Qt.quit();
            break;
         default:
            event.accepted = false;
         }
      }
   }
}
