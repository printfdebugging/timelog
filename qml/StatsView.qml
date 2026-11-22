// Each configured category over the weeks of this year, one column of whole hours a week, and the
// hours of the whole year at the end of the row. The ground of a cell deepens with the hours,
// measured against the longest week of its own row, so each row reads as the course of that
// category alone.
//
// The plus beside a category opens it: a row for each last piece of the tags its entries were
// filed under stands under it, each with a total of its own, and the category leaves its own total
// out while it is open.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property SheetModel sheet

   readonly property var table: page.sheet.tagsByWeek
   readonly property int nameWidth: 150
   readonly property int totalWidth: 56
   // How far a part is set in under its category.
   readonly property int indent: 16
   // The weeks share the width of the page, down to the narrowest cell two figures fit in. Below
   // that the table scrolls sideways.
   readonly property int cellWidth: Math.max(22, Math.floor((page.width - 48 - page.nameWidth - page.totalWidth) / Math.max(1, page.table.weeks.length)))
   readonly property int tableWidth: page.nameWidth + page.table.weeks.length * page.cellWidth + page.totalWidth

   // The names of the categories that are open, each mapped to true.
   property var opened: ({})
   // The key of the row a click has picked out, and empty while none is. A category's key is its
   // name, and a part's is the name of its category, a colon, a space and its own name.
   property string chosen: ""

   function choose(key) {
      page.chosen = page.chosen === key ? "" : key;
   }

   function toggle(name) {
      const all = Object.assign({}, page.opened);
      all[name] = page.opened[name] !== true;
      page.opened = all;
   }

   // One row of the table: the name, a cell for each week, and the total, with a line under it so
   // the eye keeps to one row across the weeks. A part is set in under its category.
   component TableRow: Item {
      id: tag

      required property string key
      required property string name
      required property var cells
      // The text in the last column, empty while a category is open.
      required property string total
      required property string totalTip
      property int depth: 0
      // How many parts a category has, and whether they are shown. A part has none.
      property int parts: 0
      property bool open: false

      signal toggled

      width: page.tableWidth
      height: Ink.line

      Rectangle {
         anchors.fill: parent
         visible: page.chosen === tag.key
         color: Ink.picked
      }

      Row {
         Item {
            width: page.nameWidth
            height: Ink.line

            Text {
               id: name

               x: tag.depth * page.indent
               width: Math.min(name.implicitWidth, page.nameWidth - name.x - 28)
               height: Ink.line
               verticalAlignment: Text.AlignVCenter
               elide: Text.ElideRight
               text: tag.name
               color: tag.depth > 0 ? Ink.level2 : Ink.level1
               font.family: Ink.face
               font.pixelSize: Ink.size
            }

            MouseArea {
               objectName: "name:" + tag.key
               anchors.fill: parent
               cursorShape: Qt.PointingHandCursor
               onClicked: page.choose(tag.key)
            }

            // Opening the category, or closing it, offered only where something was logged under
            // it this year.
            Text {
               objectName: "opener:" + tag.key
               visible: tag.parts > 0
               anchors.left: name.right
               anchors.leftMargin: 8
               height: Ink.line
               verticalAlignment: Text.AlignVCenter
               text: tag.open ? "-" : "+"
               color: openerAsked.containsMouse ? Ink.bright : Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.size

               MouseArea {
                  id: openerAsked

                  anchors.fill: parent
                  anchors.margins: -4
                  hoverEnabled: true
                  cursorShape: Qt.PointingHandCursor
                  onClicked: tag.toggled()
               }
            }
         }

         Repeater {
            model: tag.cells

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
                  cursorShape: Qt.PointingHandCursor
                  onClicked: page.choose(tag.key)

                  ToolTip.visible: cellAsked.containsMouse && cell.modelData.text.length > 0
                  ToolTip.delay: 400
                  ToolTip.text: cell.modelData.tip
               }
            }
         }

         Item {
            width: page.totalWidth
            height: Ink.line

            Text {
               objectName: "total:" + tag.key
               anchors.centerIn: parent
               text: tag.total
               color: Ink.bright
               font.family: Ink.figures
               font.pixelSize: Ink.size
            }

            MouseArea {
               id: totalAsked

               anchors.fill: parent
               hoverEnabled: true
               cursorShape: Qt.PointingHandCursor
               onClicked: page.choose(tag.key)

               ToolTip.visible: totalAsked.containsMouse && tag.total.length > 0
               ToolTip.delay: 400
               ToolTip.text: tag.totalTip
            }
         }
      }

      Rectangle {
         anchors.bottom: parent.bottom
         width: page.tableWidth
         height: 1
         color: Ink.hairline
      }
   }

   Flickable {
      anchors.fill: parent
      anchors.margins: 24
      contentWidth: page.tableWidth
      contentHeight: rows.implicitHeight
      clip: true
      boundsBehavior: Flickable.StopAtBounds

      Column {
         id: rows

         Row {
            height: Ink.line

            Item {
               width: page.nameWidth
               height: Ink.line
            }

            Repeater {
               model: page.table.weeks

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
               width: page.totalWidth
               height: Ink.line
               verticalAlignment: Text.AlignVCenter
               horizontalAlignment: Text.AlignHCenter
               text: "total"
               color: Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.small
            }
         }

         // A category and, while it is open, its parts. Opening one makes the rows of its parts
         // and leaves every other row as it is.
         Repeater {
            model: page.table.rows

            Column {
               id: category

               required property var modelData

               readonly property bool open: page.opened[category.modelData.name] === true

               TableRow {
                  key: category.modelData.name
                  name: category.modelData.name
                  cells: category.modelData.cells
                  total: category.open ? "" : category.modelData.total
                  totalTip: category.modelData.totalTip
                  parts: category.modelData.parts
                  open: category.open

                  onToggled: page.toggle(category.modelData.name)
               }

               // The parts are worked out only for a category that is open.
               Repeater {
                  model: category.open ? page.sheet.partsOf(category.modelData.name) : []

                  TableRow {
                     required property var modelData

                     key: category.modelData.name + ": " + modelData.name
                     name: modelData.name
                     cells: modelData.cells
                     total: modelData.total
                     totalTip: modelData.totalTip
                     depth: 1
                  }
               }
            }
         }
      }

      // A line down each side of every week and of the totals, from the first row of hours to the
      // last.
      Repeater {
         model: page.table.weeks.length + 2

         Rectangle {
            required property int index

            x: index <= page.table.weeks.length ? page.nameWidth + index * page.cellWidth : page.tableWidth - 1
            y: Ink.line
            width: 1
            height: rows.implicitHeight - Ink.line
            color: Ink.hairline
         }
      }
   }
}
