// Today and the day after it, one under the other in one column that scrolls, each on a timeline
// of its own with the same hours. A line crosses today at the current time.
//
// Every row stands for half an hour. An hour is named on the row it starts, and an event starts on
// the row its start time falls in, so the name of an event reads across from the hour it begins
// at. The name of the day in view stays at the top while its hours scroll under it.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: pane

   required property Planner planner

   // The height of one row. It is tighter than a row of the timesheet, so a working day fits in
   // the pane.
   readonly property int row: 20
   readonly property int gutter: 44
   readonly property int margin: 12
   readonly property int heading: 44
   // The room between the end of one day and the rule over the next.
   readonly property int gap: 16
   readonly property real eventsX: pane.margin + pane.gutter
   readonly property real eventsWidth: pane.width - pane.eventsX - pane.margin

   // How many rows of all-day events a day has, up to two. The second row of a day that has more
   // says how many are left out.
   function allDayRows(day) {
      return Math.min(day.allDay.length, 2);
   }

   // Where the timeline of a day starts inside the day.
   function timelineY(day) {
      return pane.heading + pane.allDayRows(day) * pane.row + 4;
   }

   // Brings the line at the current time into view with an hour of the timeline above it, unless
   // it is already in view.
   function follow() {
      const today = days.itemAt(0);
      if (today === null)
         return;
      const at = today.y + pane.timelineY(today.modelData) + pane.planner.nowRow * pane.row;
      if (at < grid.contentY + pane.heading || at > grid.contentY + grid.height - pane.row)
         grid.contentY = Math.max(0, Math.min(at - pane.heading - 2 * pane.row, grid.contentHeight - grid.height));
   }

   color: Ink.panel

   Connections {
      target: pane.planner

      function onChanged() {
         pane.follow();
      }
   }

   Component.onCompleted: pane.follow()

   // The figure of the date and the name of the weekday on one line. Today's name is in the
   // colour of the line at the current time.
   component DayName: Item {
      required property var day

      height: pane.heading

      Text {
         id: figure

         x: pane.margin
         anchors.baseline: parent.bottom
         anchors.baselineOffset: -10
         text: parent.day.day
         color: parent.day.today ? Ink.bright : Ink.text
         font.family: Ink.face
         font.pixelSize: 30
         font.weight: Font.Light
      }

      Text {
         anchors.left: figure.right
         anchors.leftMargin: 10
         anchors.right: parent.right
         anchors.rightMargin: pane.margin
         anchors.baseline: figure.baseline
         elide: Text.ElideRight
         text: parent.day.weekday
         color: parent.day.today ? Ink.warn : Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.small
         font.weight: Font.DemiBold
      }
   }

   Flickable {
      id: grid

      anchors.fill: parent
      contentHeight: column.height + pane.margin
      boundsBehavior: Flickable.StopAtBounds
      clip: true
      ScrollBar.vertical: ScrollBar {}

      Column {
         id: column

         width: grid.width
         spacing: pane.gap

         Repeater {
            id: days

            model: pane.planner.days

            Item {
               id: day

               required property var modelData
               required property int index

               width: column.width
               height: pane.timelineY(day.modelData) + pane.planner.rows * pane.row

               Rectangle {
                  visible: day.index > 0
                  x: pane.margin
                  width: parent.width - 2 * pane.margin
                  height: 1
                  color: Ink.edge
               }

               DayName {
                  width: parent.width
                  day: day.modelData
               }

               Repeater {
                  model: pane.allDayRows(day.modelData)

                  Item {
                     id: allDay

                     required property int index

                     readonly property bool more: allDay.index === 1 && day.modelData.allDay.length > 2
                     readonly property var event: day.modelData.allDay[allDay.index]

                     x: pane.eventsX
                     y: pane.heading + allDay.index * pane.row
                     width: pane.eventsWidth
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
                        text: allDay.more ? (day.modelData.allDay.length - 1) + " more" : allDay.event.title
                        color: allDay.more ? Ink.faint : Ink.text
                        font.family: Ink.face
                        font.pixelSize: Ink.small
                     }
                  }
               }

               Item {
                  id: timeline

                  y: pane.timelineY(day.modelData)
                  width: parent.width
                  height: pane.planner.rows * pane.row

                  // An hour starts on every second row. Its name sits in the gutter on that row
                  // and a faint line runs across at its top.
                  Repeater {
                     model: pane.planner.rows / 2

                     Item {
                        required property int index

                        readonly property int hour: pane.planner.firstHour + index

                        y: index * 2 * pane.row
                        width: timeline.width
                        height: pane.row

                        Rectangle {
                           x: pane.eventsX
                           width: pane.eventsWidth
                           height: 1
                           color: Ink.strip
                        }

                        // On today the name of the hour gives way to the time beside the line
                        // when the two would meet.
                        Text {
                           x: pane.margin
                           width: pane.gutter - 8
                           height: pane.row
                           horizontalAlignment: Text.AlignRight
                           verticalAlignment: Text.AlignVCenter
                           visible: !day.modelData.today || Math.abs(parent.y + pane.row / 2 - pane.planner.nowRow * pane.row) > pane.row * 0.7
                           text: (parent.hour < 10 ? "0" : "") + (parent.hour % 24) + ":00"
                           color: Ink.faint
                           font.family: Ink.face
                           font.pixelSize: Ink.small
                        }
                     }
                  }

                  Repeater {
                     model: day.modelData.events

                     // An event is a box with round corners over the rows it covers. The track
                     // down its left side stands inside the box, held in from the top, the bottom
                     // and the left edge by the same gap. The name is on the first row and the
                     // time on the second, where the event covers two.
                     Item {
                        id: event

                        required property var modelData

                        readonly property real laneWidth: pane.eventsWidth / event.modelData.lanes

                        x: pane.eventsX + event.modelData.lane * event.laneWidth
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

                  // The current time: a line across today with a dot where it starts, and the
                  // time itself in the gutter.
                  Item {
                     visible: day.modelData.today
                     y: pane.planner.nowRow * pane.row
                     width: timeline.width

                     Rectangle {
                        x: pane.eventsX
                        y: -1
                        width: pane.eventsWidth
                        height: 2
                        color: Ink.warn
                     }

                     Rectangle {
                        x: pane.eventsX - 4
                        y: -4
                        width: 8
                        height: 8
                        radius: 4
                        color: Ink.warn
                     }

                     Text {
                        x: pane.margin
                        y: -pane.row / 2
                        width: pane.gutter - 8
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
            }
         }
      }
   }

   // The name of the day whose hours are in view, once its own name has scrolled away above them.
   Rectangle {
      id: pinned

      readonly property var shown: {
         let held = null;
         for (let at = 0; at < days.count; at++) {
            const one = days.itemAt(at);
            if (one !== null && one.y < grid.contentY)
               held = one;
         }
         return held;
      }

      visible: pinned.shown !== null
      width: grid.width
      height: pane.heading
      color: Ink.panel

      DayName {
         width: parent.width
         day: pinned.shown !== null ? pinned.shown.modelData : ({
               day: "",
               weekday: "",
               today: false
            })
      }

      Rectangle {
         anchors.bottom: parent.bottom
         x: pane.margin
         width: parent.width - 2 * pane.margin
         height: 1
         color: Ink.edge
      }
   }

   Text {
      anchors.centerIn: parent
      width: parent.width - 2 * pane.margin
      visible: pane.planner.missing.length > 0
      horizontalAlignment: Text.AlignHCenter
      wrapMode: Text.WrapAnywhere
      text: "no calendar at " + pane.planner.missing
      color: Ink.faint
      font.family: Ink.face
      font.pixelSize: Ink.small
   }
}
