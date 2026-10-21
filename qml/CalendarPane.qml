// Today and the two days after it on one timeline, with a line across today at the current time.
// Today takes the left half of the pane, under its name and its date in large figures, and the two
// days after it share the right half.
//
// Every row is as tall as a row of a terminal and stands for half an hour. An hour is named on the
// row it starts, and an event starts on the row its start time falls in, so the name of an event
// reads across from the hour it begins at.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: pane

   required property Planner planner

   // The height of one row. It is tighter than a row of the timesheet, so a working day fits in
   // the pane.
   readonly property int row: 20
   readonly property int gutter: 64
   readonly property int gap: 12
   readonly property int margin: 16
   readonly property int count: Math.max(1, pane.planner.days.length)
   // The width of one of the later days. Today is two of these wide, with a gap more.
   readonly property real unit: (pane.width - 2 * pane.margin - pane.gutter - (pane.count - 1) * pane.gap) / (pane.count + 1)
   // The room the day names take above the all-day rows. Today's date is set large in it.
   readonly property int heading: 52

   // As many rows of all-day events as the busiest day has, up to two. The second row of a day
   // that has more says how many are left out.
   readonly property int allDayRows: {
      let most = 0;
      for (const day of pane.planner.days)
         most = Math.max(most, Math.min(day.allDay.length, 2));
      return most;
   }

   function columnX(index) {
      if (index === 0)
         return pane.margin + pane.gutter;
      return pane.margin + pane.gutter + 2 * pane.unit + pane.gap + (index - 1) * (pane.unit + pane.gap);
   }

   function columnWidth(index) {
      return index === 0 ? 2 * pane.unit : pane.unit;
   }

   // Brings the line at the current time into view with an hour of the timeline above it, unless
   // it is already in view.
   function follow() {
      const at = pane.planner.nowRow * pane.row;
      if (at < grid.contentY || at > grid.contentY + grid.height - pane.row)
         grid.contentY = Math.max(0, Math.min(at - 2 * pane.row, grid.contentHeight - grid.height));
   }

   color: Ink.panel

   Connections {
      target: pane.planner

      function onChanged() {
         pane.follow();
      }
   }

   Component.onCompleted: pane.follow()

   // Today's name in the colour of the line at the current time, and its date in large figures
   // under it.
   Text {
      x: pane.columnX(0)
      y: pane.margin - 4
      width: pane.columnWidth(0)
      elide: Text.ElideRight
      text: pane.planner.days.length > 0 ? pane.planner.days[0].weekday : ""
      color: Ink.warn
      font.family: Ink.face
      font.pixelSize: Ink.small
      font.weight: Font.DemiBold
   }

   Text {
      x: pane.columnX(0) - 2
      y: pane.margin + 8
      text: pane.planner.days.length > 0 ? pane.planner.days[0].day : ""
      color: Ink.bright
      font.family: Ink.face
      font.pixelSize: 30
      font.weight: Font.Light
   }

   // The later days are named on the line the date of today ends on.
   Repeater {
      model: pane.planner.days

      Text {
         required property var modelData
         required property int index

         visible: index > 0
         x: pane.columnX(index)
         y: pane.margin + pane.heading - pane.row
         width: pane.columnWidth(index)
         height: pane.row
         verticalAlignment: Text.AlignVCenter
         elide: Text.ElideRight
         text: modelData.label
         color: Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.small
         font.weight: Font.DemiBold
      }
   }

   Repeater {
      model: pane.planner.days

      Item {
         id: column

         required property var modelData
         required property int index

         x: pane.columnX(index)
         y: pane.margin + pane.heading + 4
         width: pane.columnWidth(index)
         height: pane.allDayRows * pane.row

         Repeater {
            model: Math.min(column.modelData.allDay.length, pane.allDayRows)

            Item {
               id: allDay

               required property int index

               readonly property bool more: allDay.index === pane.allDayRows - 1 && column.modelData.allDay.length > pane.allDayRows
               readonly property var event: column.modelData.allDay[allDay.index]

               y: allDay.index * pane.row
               width: column.width
               height: pane.row

               Rectangle {
                  anchors.fill: parent
                  anchors.bottomMargin: 2
                  radius: 4
                  visible: !allDay.more
                  color: Ink.source(allDay.event.source)
                  opacity: 0.18
               }

               Rectangle {
                  x: 3
                  y: 3
                  width: 3
                  height: parent.height - 8
                  radius: 1.5
                  color: allDay.more ? Ink.faint : Ink.source(allDay.event.source)
               }

               Text {
                  x: 14
                  width: parent.width - 14
                  height: parent.height
                  verticalAlignment: Text.AlignVCenter
                  elide: Text.ElideRight
                  text: allDay.more ? (column.modelData.allDay.length - pane.allDayRows + 1) + " more" : allDay.event.title
                  color: allDay.more ? Ink.faint : Ink.text
                  font.family: Ink.face
                  font.pixelSize: Ink.small
               }
            }
         }
      }
   }

   Rectangle {
      id: rule

      x: pane.margin
      y: pane.margin + pane.heading + pane.allDayRows * pane.row + 8
      width: pane.width - 2 * pane.margin
      height: 1
      color: Ink.edge
   }

   Flickable {
      id: grid

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: rule.bottom
      anchors.bottom: parent.bottom
      anchors.topMargin: 4
      anchors.bottomMargin: pane.margin
      contentHeight: pane.planner.rows * pane.row
      boundsBehavior: Flickable.StopAtBounds
      clip: true
      ScrollBar.vertical: ScrollBar {}

      // An hour starts on every second row. Its name sits in the gutter on that row and a faint
      // line runs across at its top.
      Repeater {
         model: pane.planner.rows / 2

         Item {
            required property int index

            readonly property int hour: pane.planner.firstHour + index

            y: index * 2 * pane.row
            width: grid.width
            height: pane.row

            Rectangle {
               x: pane.margin + pane.gutter
               width: parent.width - x - pane.margin
               height: 1
               color: Ink.strip
            }

            // The name of the hour gives way to the time beside the line when the two would meet.
            Text {
               x: pane.margin
               width: pane.gutter - 14
               height: pane.row
               horizontalAlignment: Text.AlignRight
               verticalAlignment: Text.AlignVCenter
               visible: Math.abs(parent.y + pane.row / 2 - pane.planner.nowRow * pane.row) > pane.row * 0.7
               text: (parent.hour < 10 ? "0" : "") + (parent.hour % 24) + ":00"
               color: Ink.faint
               font.family: Ink.face
               font.pixelSize: Ink.small
            }
         }
      }

      Repeater {
         model: pane.planner.days

         Item {
            id: day

            required property var modelData
            required property int index

            x: pane.columnX(index)
            width: pane.columnWidth(index)
            height: grid.contentHeight

            Repeater {
               model: day.modelData.events

               // An event is a box with round corners over the rows it covers. The track down its
               // left side stands inside the box, held in from the top, the bottom and the left
               // edge by the same gap. The name is on the first row and the time on the second,
               // where the event covers two.
               Item {
                  id: event

                  required property var modelData

                  readonly property real laneWidth: day.width / event.modelData.lanes

                  x: event.modelData.lane * event.laneWidth
                  y: event.modelData.row * pane.row
                  width: event.laneWidth - 4
                  height: event.modelData.span * pane.row
                  opacity: event.modelData.past ? 0.45 : 1

                  Rectangle {
                     anchors.fill: parent
                     anchors.bottomMargin: 1
                     radius: 4
                     color: Ink.source(event.modelData.source)
                     opacity: 0.18
                  }

                  Rectangle {
                     x: 3
                     y: 3
                     width: 3
                     height: parent.height - 7
                     radius: 1.5
                     color: Ink.source(event.modelData.source)
                  }

                  Text {
                     x: 14
                     width: parent.width - 14
                     height: pane.row
                     verticalAlignment: Text.AlignVCenter
                     elide: Text.ElideRight
                     text: event.modelData.title
                     color: Ink.bright
                     font.family: Ink.face
                     font.pixelSize: Ink.small
                     font.weight: Font.DemiBold
                  }

                  Text {
                     x: 14
                     y: pane.row
                     width: parent.width - 14
                     height: pane.row
                     visible: event.modelData.span > 1
                     verticalAlignment: Text.AlignVCenter
                     elide: Text.ElideRight
                     text: event.modelData.time + (event.modelData.location.length > 0 ? "  " + event.modelData.location : "")
                     color: Ink.faint
                     font.family: Ink.face
                     font.pixelSize: Ink.small
                  }
               }
            }
         }
      }

      // The current time: a line across today with a dot where it starts, and the time itself in
      // the gutter.
      Item {
         y: pane.planner.nowRow * pane.row
         width: grid.width

         Rectangle {
            x: pane.columnX(0)
            y: -1
            width: pane.columnWidth(0)
            height: 2
            color: Ink.warn
         }

         Rectangle {
            x: pane.columnX(0) - 4
            y: -4
            width: 8
            height: 8
            radius: 4
            color: Ink.warn
         }

         Text {
            x: pane.margin
            y: -pane.row / 2
            width: pane.gutter - 14
            height: pane.row
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: pane.planner.nowText
            color: Ink.warn
            font.family: Ink.face
            font.pixelSize: Ink.small
            font.weight: Font.DemiBold
         }
      }
   }

   Text {
      anchors.centerIn: grid
      width: grid.width - 2 * pane.margin
      visible: pane.planner.missing.length > 0
      horizontalAlignment: Text.AlignHCenter
      wrapMode: Text.WrapAnywhere
      text: "no calendar at " + pane.planner.missing
      color: Ink.faint
      font.family: Ink.face
      font.pixelSize: Ink.small
   }
}
