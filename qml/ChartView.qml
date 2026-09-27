// Hours a day over the whole log, with the legend as the control.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property ChartModel chart: page.controller.chart

   // The fewest days the plot is asked to show at once, so that a week still spreads across it.
   readonly property int leastDays: Math.min(4, Math.max(2, page.chart.dayCount))

   readonly property var swatches: {
      const held = [];
      for (let at = 0; at < 48; ++at)
         held.push(Solarized.seriesColour(at));
      return held;
   }

   // Everything the page can do, named once. The keys below and the buttons further down both
   // come here, so a key and the button printed with it can never come apart.
   function activate(what) {
      switch (what) {
      case "area":
         page.chart.depth = 0;
         return true;
      case "task":
         page.chart.depth = 1;
         return true;
      case "slack":
         page.chart.countSlack = !page.chart.countSlack;
         return true;
      case "curves":
         plot.shape = 0;
         return true;
      case "updown":
         plot.shape = 1;
         return true;
      case "lines":
         plot.shape = 2;
         return true;
      case "wider":
         page.showDays(plot.daysShown * 1.5);
         return true;
      case "closer":
         page.showDays(plot.daysShown / 1.5);
         return true;
      case "fit":
         page.fit();
         return true;
      case "all":
         page.chart.toggleEverything();
         return true;
      }
      return false;
   }

   // The keys of this page and no other, so the same letter is free to mean something else
   // wherever else it is pressed.
   function pressed(key, modifiers) {
      if (modifiers & Qt.ControlModifier)
         return false;
      switch (key) {
      case Qt.Key_A:
         return page.activate("area");
      case Qt.Key_T:
         return page.activate("task");
      case Qt.Key_S:
         return page.activate("slack");
      case Qt.Key_C:
         return page.activate("curves");
      case Qt.Key_U:
         return page.activate("updown");
      case Qt.Key_L:
         return page.activate("lines");
      case Qt.Key_Minus:
         return page.activate("wider");
      case Qt.Key_Plus:
      case Qt.Key_Equal:
         return page.activate("closer");
      case Qt.Key_F:
         return page.activate("fit");
      case Qt.Key_H:
         return page.activate("all");
      }
      return false;
   }

   function showDays(count) {
      const wide = Math.max(page.leastDays, Math.min(page.chart.dayCount, Math.round(count)));
      const middle = plot.firstDay + plot.daysShown / 2;
      plot.daysShown = wide;
      plot.firstDay = Math.max(0, Math.min(page.chart.dayCount - wide, Math.round(middle - wide / 2)));
      slider.value = page.sliderAt(wide);
   }

   function fit() {
      plot.daysShown = Math.max(page.leastDays, page.chart.dayCount);
      plot.firstDay = 0;
      slider.value = 0;
   }

   // The slider runs over the number of days on the screen by its logarithm, so one step of the
   // handle is the same proportion of a change wherever the handle is.
   function sliderAt(count) {
      if (page.chart.dayCount <= page.leastDays)
         return 0;
      const wide = Math.max(page.leastDays, Math.min(page.chart.dayCount, count));
      return 100 * Math.log(page.chart.dayCount / wide) / Math.log(page.chart.dayCount / page.leastDays);
   }

   function daysAt(position) {
      if (page.chart.dayCount <= page.leastDays)
         return page.chart.dayCount;
      return page.chart.dayCount * Math.pow(page.leastDays / page.chart.dayCount, position / 100);
   }

   Connections {
      target: page.chart
      function onChartChanged() {
         if (plot.daysShown > page.chart.dayCount || plot.firstDay + plot.daysShown > page.chart.dayCount)
            page.fit();
      }
   }

   Component.onCompleted: page.fit()

   Column {
      anchors.fill: parent
      spacing: 0

      // ------------------------------------------------------------------ the controls

      Item {
         width: parent.width
         height: 38

         Row {
            id: depths

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 16

            Pills {
               names: ["area", "task"]
               keys: ["a", "t"]
               shown: page.chart.depth
               onPicked: function (at) {
                  page.activate(at === 0 ? "area" : "task");
               }
            }

            Ticker {
               text: "count slacking"
               key: "s"
               on: page.chart.countSlack
               onToggled: page.activate("slack")
            }
         }

         Row {
            id: zoom

            // The slider is the elastic part of the row. A narrow window takes its width away
            // rather than pushing the buttons off the edge.
            readonly property real room: page.width - 24 - depths.width - 24 - 3 * 34 - 3 * spacing

            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            Stud {
               text: "-"
               key: "-"
               onTapped: page.activate("wider")
            }

            Slider {
               id: slider

               // The keyboard belongs to the page, not to the slider, so the keys that change the
               // view keep working after it has been dragged.
               focusPolicy: Qt.NoFocus
               anchors.verticalCenter: parent.verticalCenter
               width: Math.max(40, Math.min(140, zoom.room))
               from: 0
               to: 100
               onMoved: page.showDays(page.daysAt(value))

               background: Rectangle {
                  x: 0
                  y: slider.height / 2 - height / 2
                  width: slider.width
                  height: 3
                  radius: 1
                  color: Solarized.base02
               }

               handle: Rectangle {
                  x: slider.visualPosition * (slider.width - width)
                  y: slider.height / 2 - height / 2
                  width: 12
                  height: 12
                  radius: 6
                  color: slider.pressed ? Solarized.blue : Solarized.base00
               }
            }

            Stud {
               text: "+"
               key: "+"
               onTapped: page.activate("closer")
            }

            Stud {
               text: "fit"
               key: "f"
               onTapped: page.activate("fit")
            }
         }
      }

      // ------------------------------------------------------------------ the plot

      // The row is tall enough to hold a pill whole. Anything hanging below it is painted over by
      // the plot, which fills its own background before it draws.
      Item {
         width: parent.width
         height: 32

         Text {
            id: heading

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "HOURS A DAY"
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Text {
            anchors.left: heading.right
            anchors.leftMargin: 18
            anchors.right: shapes.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: page.chart.dayCount === 0 ? "nothing logged" : page.chart.periodText + "   " + page.chart.totalText + " over " + page.chart.dayCount + " days, " + page.chart.averageText + " a day"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
         }

         Pills {
            id: shapes

            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            names: ["curves", "up and down", "lines"]
            keys: ["c", "u", "l"]
            shown: plot.shape
            onPicked: function (at) {
               page.activate(["curves", "updown", "lines"][at]);
            }
         }
      }

      Item {
         width: parent.width
         // The plot is held to a height a chart reads well at. Left to fill what the legend does
         // not want it grows to the whole page on a log with nothing in it yet, which draws an
         // hour of scale over five hundred pixels.
         height: Math.max(180, Math.min(420, page.height - 38 - 32 - legend.height - 18))

         ChartItem {
            id: plot

            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 12
            model: page.chart
            colours: page.swatches
            paper: Solarized.base03
            grid: Solarized.base02
            axis: Solarized.base01
            ink: Solarized.base1
            faint: Solarized.base01
            face: Solarized.face
         }

         MouseArea {
            id: pointer

            property real heldAt: 0
            property real heldDay: 0

            anchors.fill: plot
            hoverEnabled: true
            cursorShape: pressed ? Qt.ClosedHandCursor : Qt.ArrowCursor

            onPressed: function (mouse) {
               heldAt = mouse.x;
               heldDay = plot.firstDay;
            }

            onPositionChanged: function (mouse) {
               if (pressed) {
                  const moved = (mouse.x - heldAt) / plot.dayWidth();
                  plot.firstDay = Math.max(0, Math.min(page.chart.dayCount - plot.daysShown, heldDay - moved));
                  slider.value = page.sliderAt(plot.daysShown);
                  return;
               }
               const found = plot.probe(mouse.x, mouse.y);
               plot.hoverDay = found.index === undefined ? -1 : found.index;
               plot.hoverSeries = found.series;
               plot.hoverBelow = found.below === true;
               tip.held = found;
               tip.x = Math.max(4, Math.min(plot.width - tip.width - 4, mouse.x + 16));
               tip.y = Math.max(4, Math.min(plot.height - tip.height - 4, mouse.y - tip.height - 14));
            }

            onExited: {
               plot.hoverDay = -1;
               plot.hoverSeries = -1;
               tip.held = null;
            }
         }

         // The tooltip stands clear of the pointer rather than coming up under its tip.
         Rectangle {
            id: tip

            property var held: null

            visible: tip.held !== null && plot.hoverDay >= 0
            color: Solarized.base02
            border.color: Solarized.base01
            border.width: 1
            radius: 4
            width: body.width + 20
            height: body.height + 14

            Column {
               id: body

               anchors.centerIn: parent
               spacing: 3

               Text {
                  text: tip.held ? tip.held.day : ""
                  color: Solarized.base1
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 1
                  font.bold: true
               }

               // The whole day, longest first. The one the pointer is asking about is picked out,
               // since that is the question, but the rest of the day is the answer worth having.
               Repeater {
                  model: tip.held && tip.held.rows ? tip.held.rows : []

                  delegate: Row {
                     required property var modelData

                     spacing: 7

                     Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 8
                        height: 8
                        radius: 2
                        color: Solarized.seriesColour(parent.modelData.colour)
                     }

                     Text {
                        width: 118
                        elide: Text.ElideRight
                        text: parent.modelData.name
                        color: parent.modelData.marked ? Solarized.base1 : Solarized.base0
                        font.family: Solarized.face
                        font.pixelSize: Solarized.size - 1
                        font.bold: parent.modelData.marked
                     }

                     Text {
                        width: 56
                        horizontalAlignment: Text.AlignRight
                        text: parent.modelData.spent
                        color: parent.modelData.marked ? Solarized.base1 : Solarized.base01
                        font.family: Solarized.face
                        font.pixelSize: Solarized.size - 1
                        font.bold: parent.modelData.marked
                     }
                  }
               }

               Text {
                  visible: tip.held !== null && tip.held.more > 0
                  text: tip.held && tip.held.more > 0 ? "and " + tip.held.more + " more   " + tip.held.moreSpent : ""
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 2
               }

               Text {
                  text: tip.held ? (tip.held.logged ? "the day  " + tip.held.total : "nothing logged") : ""
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 2
               }
            }
         }
      }

      // ------------------------------------------------------------------ the legend

      Column {
         id: legend

         width: parent.width
         height: Math.min(page.height * 0.42, rows.contentHeight + 36)
         spacing: 0

         Item {
            width: parent.width
            height: 30

            Text {
               anchors.left: parent.left
               anchors.leftMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               text: "LEGEND"
               color: Solarized.base1
               font.family: Solarized.face
               font.pixelSize: Solarized.size - 1
               font.bold: true
            }

            Stud {
               anchors.right: parent.right
               anchors.rightMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               text: page.chart.anythingHidden ? "show all" : "hide all"
               key: "h"
               onTapped: page.activate("all")
            }
         }

         ListView {
            id: rows

            width: parent.width
            height: parent.height - 30
            clip: true
            model: page.chart
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: Item {
               id: line

               required property int index
               required property bool isGroup
               required property string name
               required property string spent
               required property int colour
               required property bool on
               required property bool partial
               required property bool below

               width: rows.width
               height: 21

               Rectangle {
                  anchors.fill: parent
                  color: Solarized.base02
                  opacity: 0.55
                  visible: reach.containsMouse
               }

               // The box is the swatch. One fact, drawn once: the colour says which band it is and
               // the fill says whether that band is on the chart.
               Rectangle {
                  id: box

                  x: line.isGroup ? 14 : 30
                  anchors.verticalCenter: parent.verticalCenter
                  width: 11
                  height: 11
                  radius: 2
                  color: line.on && !line.partial ? Solarized.seriesColour(line.colour) : "transparent"
                  border.width: 1
                  border.color: line.on ? Solarized.seriesColour(line.colour) : Solarized.base01
                  antialiasing: false

                  Rectangle {
                     anchors.centerIn: parent
                     width: 5
                     height: 5
                     color: Solarized.seriesColour(line.colour)
                     visible: line.partial
                     antialiasing: false
                  }
               }

               Text {
                  anchors.left: box.right
                  anchors.leftMargin: 8
                  anchors.right: time.left
                  anchors.rightMargin: 10
                  anchors.verticalCenter: parent.verticalCenter
                  elide: Text.ElideRight
                  text: line.name
                  color: !line.on ? Solarized.base01 : (line.isGroup ? Solarized.base1 : Solarized.base0)
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - (line.isGroup ? 0 : 1)
                  font.bold: line.isGroup
                  opacity: line.on ? 1 : 0.55
               }

               Text {
                  id: time

                  anchors.right: side.left
                  anchors.rightMargin: 10
                  anchors.verticalCenter: parent.verticalCenter
                  text: line.spent
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 1
                  opacity: line.on ? 1 : 0.55
               }

               // Which side of the axis the row is drawn on in the up and down shape. A plus is
               // above the line and a minus below it, and a group shows a minus when any one of
               // the tasks under it is. Always painted, so nothing shifts under the pointer.
               Text {
                  id: side

                  anchors.right: parent.right
                  anchors.rightMargin: 14
                  anchors.verticalCenter: parent.verticalCenter
                  width: 16
                  horizontalAlignment: Text.AlignHCenter
                  text: line.below ? "-" : "+"
                  color: line.below ? Solarized.base1 : (sideReach.containsMouse ? Solarized.base1 : Solarized.base01)
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size

                  MouseArea {
                     id: sideReach

                     anchors.fill: parent
                     anchors.margins: -4
                     hoverEnabled: true
                     onClicked: page.chart.toggleSide(line.index)
                  }
               }

               MouseArea {
                  id: reach

                  anchors.left: parent.left
                  anchors.right: side.left
                  anchors.top: parent.top
                  anchors.bottom: parent.bottom
                  hoverEnabled: true
                  onClicked: page.chart.toggle(line.index)
               }
            }
         }
      }
   }
}
