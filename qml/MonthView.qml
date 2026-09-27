// The month: a line per box with what it had against what it owed over the days so far.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   Column {
      anchors.fill: parent
      spacing: 0

      Item {
         width: parent.width
         height: 32

         Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: page.controller.monthName.toUpperCase() + "  " + page.controller.year
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }
      }

      ListView {
         width: parent.width
         height: parent.height - 32
         clip: true
         model: page.controller.monthTotals
         boundsBehavior: Flickable.StopAtBounds
         ScrollBar.vertical: ScrollBar {}

         delegate: Item {
            id: row

            required property string label
            required property string done
            required property string wants
            required property real share

            width: ListView.view.width
            height: 24

            Text {
               id: name

               x: 12
               anchors.verticalCenter: parent.verticalCenter
               width: 130
               elide: Text.ElideRight
               text: row.label
               color: row.share >= 1 ? Solarized.green : Solarized.base0
               font.family: Solarized.face
               font.pixelSize: Solarized.size
            }

            Text {
               id: numbers

               anchors.right: parent.right
               anchors.rightMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               text: row.done + " / " + row.wants
               color: Solarized.base01
               font.family: Solarized.face
               font.pixelSize: Solarized.size
            }

            Meter {
               anchors.verticalCenter: parent.verticalCenter
               x: name.x + name.width + 10
               width: Math.max(0, numbers.x - x - 12)
               share: row.share
               lit: Solarized.base00
            }
         }
      }
   }
}
