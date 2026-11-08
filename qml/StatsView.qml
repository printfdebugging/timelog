// Each configured category over the last half year, one column of whole hours a week, newest on the
// right. The ground of a cell deepens with the hours, measured against the longest week of its own
// row, so each row reads as the course of that tag alone.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property SheetModel sheet

   readonly property var table: page.sheet.tagsByWeek
   readonly property int nameWidth: 160
   readonly property int cellWidth: 34
   readonly property int changeWidth: 56
   // As many of the newest weeks as the page has room for.
   readonly property int shown: Math.max(1, Math.min(page.table.weeks.length, Math.floor((page.width - 48 - page.nameWidth - page.changeWidth) / page.cellWidth)))
   readonly property int skipped: page.table.weeks.length - page.shown

   Flickable {
      anchors.fill: parent
      anchors.margins: 24
      contentHeight: rows.implicitHeight
      clip: true
      boundsBehavior: Flickable.StopAtBounds

      Column {
         id: rows

         readonly property int tableWidth: page.nameWidth + page.shown * page.cellWidth + page.changeWidth

         width: parent.width

         Row {
            height: Ink.line

            Item {
               width: page.nameWidth
               height: Ink.line
            }

            Repeater {
               model: page.table.weeks.slice(page.skipped)

               Text {
                  required property var modelData

                  width: page.cellWidth
                  height: Ink.line
                  verticalAlignment: Text.AlignVCenter
                  text: modelData.month
                  color: Ink.faint
                  font.family: Ink.face
                  font.pixelSize: Ink.small
               }
            }

            Text {
               width: page.changeWidth
               height: Ink.line
               horizontalAlignment: Text.AlignRight
               verticalAlignment: Text.AlignVCenter
               text: "change"
               color: Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.small
            }
         }

         Repeater {
            model: page.table.rows

            Row {
               id: tag

               required property var modelData

               height: Ink.line

               Text {
                  width: page.nameWidth
                  height: Ink.line
                  verticalAlignment: Text.AlignVCenter
                  elide: Text.ElideRight
                  text: tag.modelData.name
                  color: Ink.level1
                  font.family: Ink.face
                  font.pixelSize: Ink.size
               }

               Repeater {
                  model: tag.modelData.cells.slice(page.skipped)

                  Rectangle {
                     id: cell

                     required property var modelData

                     width: page.cellWidth
                     height: Ink.line
                     // The deepest ground stops where bright text still reads at 5.5 to 1 on it.
                     color: cell.modelData.share > 0 ? Qt.rgba(Ink.lit.r, Ink.lit.g, Ink.lit.b, 0.12 + 0.33 * cell.modelData.share) : "transparent"
                     border.width: 1
                     border.color: Ink.page

                     Text {
                        anchors.centerIn: parent
                        text: cell.modelData.text
                        color: cell.modelData.share > 0 ? Ink.bright : Ink.faint
                        font.family: Ink.figures
                        font.pixelSize: Ink.size
                     }

                     MouseArea {
                        id: cellAsked

                        anchors.fill: parent
                        hoverEnabled: true

                        ToolTip.visible: cellAsked.containsMouse
                        ToolTip.delay: 400
                        ToolTip.text: cell.modelData.tip
                     }
                  }
               }

               Text {
                  width: page.changeWidth
                  height: Ink.line
                  horizontalAlignment: Text.AlignRight
                  verticalAlignment: Text.AlignVCenter
                  text: tag.modelData.change
                  color: tag.modelData.change === "-" ? Ink.faint : Ink.text
                  font.family: Ink.figures
                  font.pixelSize: Ink.size
               }
            }
         }
      }

      // A line under each row, in the gap between its cells and the next row's, so the eye keeps
      // to one category across the weeks.
      Repeater {
         model: page.table.rows.length

         Rectangle {
            required property int index

            y: (index + 2) * Ink.line - 1
            width: rows.tableWidth
            height: 1
            color: Ink.hairline
         }
      }

      // A line down each side of every week, from the first row of hours to the last.
      Repeater {
         model: page.shown + 1

         Rectangle {
            required property int index

            x: page.nameWidth + index * page.cellWidth
            y: Ink.line
            width: 1
            height: rows.implicitHeight - Ink.line
            color: Ink.hairline
         }
      }
   }
}
