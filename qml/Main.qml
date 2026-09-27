// The window. One question, asked once a day: did enough of what mattered actually happen.

import QtQuick
import QtQuick.Controls
import Timelog

ApplicationWindow {
   id: window

   property alias controller: day.controller

   // Zero is the day, one the month, two the year, three the chart, four the report.
   property int page: 0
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

      Row {
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         spacing: 10

         Repeater {
            model: [
               {
                  "name": "day",
                  "key": "1"
               },
               {
                  "name": "month",
                  "key": "2"
               },
               {
                  "name": "year",
                  "key": "3"
               },
               {
                  "name": "chart",
                  "key": "4"
               },
               {
                  "name": "report",
                  "key": "5"
               }
            ]

            delegate: Text {
               required property int index
               required property var modelData

               text: modelData.key + " " + modelData.name
               color: window.page === index ? Solarized.base1 : Solarized.base01
               font.family: Solarized.face
               font.pixelSize: Solarized.size
               font.bold: window.page === index

               MouseArea {
                  anchors.fill: parent
                  onClicked: window.page = parent.index
               }
            }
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

      MonthView {
         controller: log
      }

      YearView {
         controller: log
      }

      ChartView {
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
         text: log.error.length > 0 ? log.error : (window.page === 4 ? "s send   ctrl-c copy   return confirm   escape stop   p prev   n next   t today   r reload   q quit" : "a add   return edit   x remove   p prev   n next   t today   r reload   q quit")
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
      focus: !field.visible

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

         // A question about sending holds the keyboard while it stands, because the one key that
         // answers it must not also be a key that does something else.
         if (log.report.asking) {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
               log.report.confirm();
            else if (event.key === Qt.Key_Escape)
               log.report.cancel();
            return;
         }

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
         case Qt.Key_M:
            window.page = 1;
            break;
         case Qt.Key_3:
         case Qt.Key_Y:
            window.page = 2;
            break;
         case Qt.Key_4:
            window.page = 3;
            break;
         case Qt.Key_5:
            window.page = 4;
            break;
         case Qt.Key_P:
            if (window.page === 4)
               report.step(-1);
            else
               log.stepDay(-1);
            break;
         case Qt.Key_N:
            if (window.page === 4)
               report.step(1);
            else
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
               window.page = 4;
            else
               log.reload();
            break;
         case Qt.Key_S:
            if (window.page === 4)
               log.report.ask();
            break;
         case Qt.Key_C:
            // The report is the one page whose text is wanted somewhere else. The plain letter is
            // already the chart, so the copy takes the modifier every other program uses for it.
            if (window.page === 4 && (event.modifiers & Qt.ControlModifier))
               report.copyReport();
            else if (!(event.modifiers & Qt.ControlModifier))
               window.page = 3;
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
