// The month: one row per day, twenty-four cells per row, then a line per box with what it had
// against what it owed.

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
            text: page.controller.monthName.toUpperCase() + "  " + page.controller.year
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Item {
            width: 1
            height: 10
         }

         // The hour names stand over the cells they belong to, every third hour.
         Item {
            width: parent.width
            height: 18

            Repeater {
               model: 24

               Text {
                  required property int index

                  visible: index % 3 === 0
                  x: 62 + index * page.cell
                  text: index
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 2
               }
            }
         }

         Repeater {
            model: page.controller.month

            delegate: Item {
               id: dayRow

               required property string date
               required property int day
               required property string weekday
               required property var hours

               width: page.width
               height: 17

               Text {
                  x: 12
                  anchors.verticalCenter: parent.verticalCenter
                  text: (dayRow.day < 10 ? "0" : "") + dayRow.day + " " + dayRow.weekday
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 1
               }

               Repeater {
                  model: 24

                  Rectangle {
                     id: cell

                     required property int index

                     x: 62 + cell.index * page.cell
                     anchors.verticalCenter: dayRow.verticalCenter
                     width: page.cell - 4
                     height: page.cell - 4
                     radius: 2
                     color: {
                        const held = dayRow.hours[cell.index];
                        if (held === 1)
                           return Solarized.green;
                        if (held === 2)
                           return Solarized.red;
                        return Solarized.base02;
                     }
                  }
               }
            }
         }

         Item {
            width: 1
            height: 18
         }

         Repeater {
            model: page.controller.monthTotals

            delegate: Item {
               id: totalRow

               required property string label
               required property string done
               required property string wants
               required property real share

               width: page.width
               height: 22

               Text {
                  id: name

                  x: 12
                  anchors.verticalCenter: parent.verticalCenter
                  width: 120
                  text: totalRow.label
                  color: totalRow.share >= 1 ? Solarized.green : Solarized.base0
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
               }

               Text {
                  id: numbers

                  anchors.right: parent.right
                  anchors.rightMargin: 12
                  anchors.verticalCenter: parent.verticalCenter
                  text: totalRow.done + " / " + totalRow.wants
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
               }

               Meter {
                  anchors.verticalCenter: parent.verticalCenter
                  x: name.x + name.width + 10
                  width: Math.max(0, numbers.x - x - 12)
                  share: totalRow.share
                  lit: Solarized.base00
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
