// The window. One question, asked once a day: did enough of what mattered actually happen.

import QtQuick
import QtQuick.Controls
import Timelog

ApplicationWindow {
   id: window

   property alias controller: sheet.controller

   property int page: 0

   function pageInView() {
      return [sheet, report][window.page];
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

      }

      Pills {
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         names: ["log", "report"]
         keys: ["1", "2"]
         shown: window.page
         onPicked: function (at) {
            window.page = at;
         }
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
         text: {
            if (log.error.length > 0)
               return log.error;
            return "a add   j k move   space open   e edit   r reload   q quit";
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
   //
   // The pages stand inside this item rather than beside it. A list hands the keyboard to itself
   // whenever its model is built again, and a key it does not want climbs to its parents, so the
   // window answers it from up here however far down the keyboard has gone.
   Item {
      id: keys

      anchors.fill: parent
      focus: true

      StackLayoutLike {
         id: body

         anchors.fill: parent
         anchors.bottomMargin: bar.height
         shown: window.page

         SheetView {
            id: sheet

            controller: log

            onKeyboard: keys.forceActiveFocus()
         }

         ReportView {
            id: report

            controller: log
         }
      }

      // A control on one of the pages may take the keyboard when it is clicked. The page takes it
      // back as soon as the view changes, so a key is never swallowed by something left focused.
      Connections {
         target: window

         function onPageChanged() {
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
         case Qt.Key_1:
            window.page = 0;
            break;
         case Qt.Key_2:
            window.page = 1;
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
            log.reload();
            break;
         case Qt.Key_A:
            // Writing an entry is the one thing the window does from anywhere, so it brings the
            // log page up and puts the cursor in the tag.
            window.page = 0;
            sheet.focusTag();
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
