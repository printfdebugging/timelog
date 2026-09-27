// The year: twelve rows, one cell per day, coloured by how much of what the day asked for
// happened. Days after today are blank.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property int cell: 14

   Flickable {
      anchors.fill: parent
      contentHeight: body.height
      clip: true
      boundsBehavior: Flickable.StopAtBounds
      ScrollBar.vertical: ScrollBar {}

      Column {
         id: body

         width: parent.width
         spacing: 0

         Item {
            width: 1
            height: 8
         }

         Text {
            x: 12
            text: page.controller.year
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Item {
            width: 1
            height: 10
         }

         Repeater {
            model: page.controller.yearGrid

            delegate: Item {
               id: monthRow

               required property string name
               required property var shares

               width: page.width
               height: 18

               Text {
                  x: 12
                  anchors.verticalCenter: parent.verticalCenter
                  text: monthRow.name
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 1
               }

               Repeater {
                  model: monthRow.shares.length

                  Rectangle {
                     id: cell

                     required property int index

                     x: 56 + cell.index * page.cell
                     anchors.verticalCenter: monthRow.verticalCenter
                     width: page.cell - 4
                     height: page.cell - 4
                     radius: 2
                     color: {
                        const share = monthRow.shares[cell.index];
                        return share < 0 ? Solarized.base02 : Solarized.levelColour(share);
                     }
                  }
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
