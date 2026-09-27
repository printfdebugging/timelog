// The day as a timeline. Every entry stands at the minute of its own stamp, and a box names itself
// the first time one of its entries is reached.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   property int current: 0

   // The line of log.txt under the cursor, and zero where the cursor is on a box.
   readonly property int currentLine: {
      const row = rows.itemAtIndex(current);
      return row && !row.isBox ? row.line : 0;
   }
   readonly property string currentText: {
      const row = rows.itemAtIndex(current);
      return row && !row.isBox ? row.text : "";
   }
   readonly property int currentBox: {
      const row = rows.itemAtIndex(current);
      return row && row.isBox ? row.boxIndex : -1;
   }

   function step(by) {
      const last = rows.count - 1;
      current = Math.max(0, Math.min(last, current + by));
      rows.positionViewAtIndex(current, ListView.Contain);
   }

   function toTop() {
      current = 0;
      rows.positionViewAtBeginning();
   }

   function toBottom() {
      current = Math.max(0, rows.count - 1);
      rows.positionViewAtEnd();
   }

   ListView {
      id: rows

      anchors.fill: parent
      clip: true
      model: page.controller.timeline
      boundsBehavior: Flickable.StopAtBounds
      ScrollBar.vertical: ScrollBar {}

      header: Item {
         width: rows.width
         height: 26

         Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.bottom: parent.bottom
            text: "THE DAY"
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }
      }

      delegate: Item {
         id: row

         required property int index
         required property bool isBox
         required property string label
         required property string text
         required property int line
         required property string clock
         required property string span
         required property string logged
         required property string wants
         required property real share
         required property int status
         required property int verdict
         required property int edge
         required property bool opens
         required property bool current
         required property bool slack
         required property int boxIndex

         width: rows.width
         height: 22

         Rectangle {
            // The box holding the day is painted from its mark to the last of its numbers rather
            // than as a band across the page.
            anchors.fill: parent
            anchors.leftMargin: 24
            anchors.rightMargin: 12
            color: Solarized.base02
            visible: row.isBox && row.current
         }

         Rectangle {
            anchors.fill: parent
            color: Solarized.blue
            opacity: 0.16
            visible: page.current === row.index
         }

         Text {
            id: edge

            x: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 14
            text: row.isBox ? (row.opens ? "┌" : " ") : (row.edge === 2 ? "└" : (row.edge === 1 ? "│" : " "))
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         Text {
            id: mark

            x: edge.x + edge.width + 4
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            horizontalAlignment: Text.AlignHCenter
            text: {
               if (row.isBox)
                  return row.status === 2 ? "✓" : (row.status === 1 ? "◐" : "○");
               if (row.verdict === 1)
                  return "✓";
               if (row.verdict === 2)
                  return "✕";
               return "·";
            }
            color: {
               if (row.isBox)
                  return row.status === 2 ? Solarized.green : (row.status === 1 ? Solarized.yellow : Solarized.base01);
               if (row.verdict === 1)
                  return Solarized.green;
               if (row.verdict === 2)
                  return Solarized.red;
               return Solarized.base01;
            }
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         Text {
            id: clock

            x: mark.x + mark.width + 6
            anchors.verticalCenter: parent.verticalCenter
            width: row.isBox ? 0 : 46
            visible: !row.isBox
            text: row.clock
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         Text {
            id: name

            x: clock.x + clock.width + (row.isBox ? 0 : 8)
            anchors.verticalCenter: parent.verticalCenter
            width: row.isBox ? 120 : (numbers.x - x - 12)
            elide: Text.ElideRight
            text: row.isBox ? row.label : row.text
            color: {
               if (row.isBox)
                  return row.status === 2 ? Solarized.green : (row.status === 1 ? Solarized.base1 : Solarized.base01);
               if (row.verdict === 2)
                  return Solarized.red;
               return Solarized.base0;
            }
            font.family: Solarized.face
            font.pixelSize: Solarized.size
            font.bold: row.isBox
         }

         Text {
            id: slack

            visible: row.slack
            anchors.verticalCenter: parent.verticalCenter
            x: numbers.x - 24
            text: "⁂"
            color: Solarized.violet
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         // Every line of the page ends on the same column, so the numbers are laid against the
         // right edge and everything else is measured back from them.
         Text {
            id: numbers

            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: row.isBox ? (row.logged + " / " + row.wants) : row.span
            color: row.isBox && row.status === 2 ? Solarized.green : Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         Meter {
            visible: row.isBox
            anchors.verticalCenter: parent.verticalCenter
            x: name.x + name.width + 10
            width: Math.max(0, numbers.x - x - 12)
            share: row.share
            lit: row.current ? Solarized.yellow : Solarized.base00
         }

         MouseArea {
            anchors.fill: parent
            onClicked: page.current = row.index
         }
      }

      footer: Column {
         width: rows.width
         spacing: 0

         Item {
            width: 1
            height: 18
         }

         Text {
            visible: page.controller.ahead.count > 0
            x: 12
            text: "STILL TO COME"
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Repeater {
            model: page.controller.ahead

            delegate: Item {
               required property string clock
               required property string label
               required property string span
               required property bool pinned

               width: rows.width
               height: 22

               Text {
                  x: 48
                  anchors.verticalCenter: parent.verticalCenter
                  text: parent.clock
                  color: parent.pinned ? Solarized.yellow : Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
               }

               Text {
                  x: 102
                  anchors.verticalCenter: parent.verticalCenter
                  text: (parent.pinned ? "◆  " : "") + parent.label
                  color: parent.pinned ? Solarized.yellow : Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
               }

               Text {
                  anchors.right: parent.right
                  anchors.rightMargin: 12
                  anchors.verticalCenter: parent.verticalCenter
                  text: parent.span
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
               }
            }
         }

         Item {
            width: 1
            height: 12
         }
      }
   }
}
