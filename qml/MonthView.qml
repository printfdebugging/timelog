// The month: one row per day, twenty-four cells per row, and a line per box with what it had
// against what it owed. The totals stand beside the grid where the window is wide enough to hold
// both, and under it where it is not.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property int cell: 20
   readonly property int label: 76
   readonly property int grid: page.label + 24 * page.cell
   readonly property bool beside: page.width > page.grid + 340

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

         Item {
            width: parent.width
            height: page.beside
               ? Math.max(days.height, totals.height + 18)
               : days.height + 18 + totals.height

            Column {
               id: days

               width: page.grid
               spacing: 0

               // The hour names stand over the cells they belong to, every third hour.
               Item {
                  width: parent.width
                  height: 18

                  Repeater {
                     model: 24

                     Text {
                        required property int index

                        visible: index % 3 === 0
                        x: page.label + index * page.cell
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

                     width: page.grid
                     height: page.cell + 2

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

                           x: page.label + cell.index * page.cell
                           anchors.verticalCenter: dayRow.verticalCenter
                           width: page.cell - 8
                           height: page.cell - 8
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
            }

            Column {
               id: totals

               x: page.beside ? page.grid + 12 : 0
               y: page.beside ? 18 : days.height + 18
               width: page.beside ? Math.max(0, page.width - page.grid - 24) : page.width
               spacing: 0

               Repeater {
                  model: page.controller.monthTotals

                  delegate: Item {
                     id: totalRow

                     required property string label
                     required property string done
                     required property string wants
                     required property real share

                     width: totals.width
                     height: 22

                     Text {
                        id: name

                        x: 12
                        anchors.verticalCenter: parent.verticalCenter
                        width: 100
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
            }
         }

         Item {
            width: 1
            height: 12
         }
      }
   }
}
