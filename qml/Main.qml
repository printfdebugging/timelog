// The window: the calendar in a narrow column on the left, then the goals for now, the goals for
// later or the timesheet
// with the row that writes an entry, one at a time under a strip of tabs, and the panels that open
// over them.

import QtQuick
import QtQuick.Controls
import Timelog

ApplicationWindow {
   id: window

   property alias controller: sheet.controller
   // Which page stands beside the calendar: "now", "later" or "timesheet".
   property string page: "now"

   width: 1680
   height: 1000
   title: "timelog"
   color: Ink.page

   // The style paints its own background over the window colour, so the dark page is set here
   // rather than left to the style's light one.
   background: Rectangle {
      color: Ink.page
   }

   // The controls take their colours from here rather than from a rule of their own, so a field
   // and a button are drawn by the style in the tones the rest of the page is drawn in.
   palette.window: Ink.page
   palette.windowText: Ink.text
   palette.base: Ink.raised
   palette.alternateBase: Ink.panel
   palette.text: Ink.text
   palette.button: Ink.raised
   palette.buttonText: Ink.text
   palette.placeholderText: Ink.faint
   palette.accent: Ink.accent
   palette.highlight: Ink.accent
   palette.highlightedText: Ink.bright
   palette.mid: Ink.edge
   palette.midlight: Ink.rule
   // The Basic style draws the edge of a tooltip in this colour, so a tooltip is a square of the
   // popup ground with a thin edge, the way a completion popup is.
   palette.dark: Ink.edge
   palette.light: Ink.edge
   palette.shadow: Ink.page
   palette.toolTipBase: Ink.raised
   palette.toolTipText: Ink.text

   // Every control takes the one face from here, a tooltip and a menu among them.
   font.family: Ink.face
   font.pixelSize: Ink.small

   Controller {
      id: log
   }

   header: Rectangle {
      height: Ink.line + 8
      color: Ink.page

      Rectangle {
         anchors.bottom: parent.bottom
         width: parent.width
         height: 1
         color: Ink.edge
      }

      Label {
         id: heading

         anchors.left: parent.left
         anchors.leftMargin: 24
         anchors.verticalCenter: parent.verticalCenter
         text: "timelog"
         color: Ink.text
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.weight: Font.DemiBold
      }

      Info {
         id: whole

         anchors.left: heading.right
         anchors.leftMargin: 10
         anchors.verticalCenter: parent.verticalCenter
         size: 17
         thickness: 1.25
         colour: wholeAsked.containsMouse ? Ink.lit : Ink.edge

         MouseArea {
            id: wholeAsked

            anchors.fill: parent
            anchors.margins: -5
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
               window.page = "timesheet";
               sheet.totalsOfLog(whole);
            }
         }
      }

      // Where the log is read from, green while it can be read and red while it cannot. A click
      // opens the choice again.
      SourceMark {
         id: source

         anchors.left: whole.right
         anchors.leftMargin: 14
         anchors.verticalCenter: parent.verticalCenter
         visible: log.ready
         server: log.server.length > 0
         size: 16
         thickness: 1.5
         colour: log.reachable ? Ink.good : Ink.bad

         MouseArea {
            id: sourceAsked

            anchors.fill: parent
            anchors.margins: -5
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: sourcePanel.ask()

            ToolTip.visible: sourceAsked.containsMouse
            ToolTip.delay: 400
            ToolTip.text: {
               if (log.server.length > 0)
                  return (log.reachable ? "connected to " : "cannot reach ") + log.server;
               return (log.reachable ? "reading " : "cannot read ") + log.chosenDirectory;
            }
         }
      }

      // The keys, and in their place whatever the window has to say: trouble with the files, or
      // what came back from a submission, which stands until the next one is asked for.
      Text {
         anchors.left: source.right
         anchors.leftMargin: 24
         anchors.right: parent.right
         anchors.rightMargin: 24
         anchors.verticalCenter: parent.verticalCenter
         horizontalAlignment: Text.AlignRight
         elide: Text.ElideLeft
         textFormat: Text.PlainText
         text: {
            if (log.error.length > 0)
               return log.error;
            if (log.submission.outcome.length > 0)
               return log.submission.outcome;
            if (window.page !== "timesheet")
               return "1 now   2 later   3 timesheet   4 stats   a write   c configure   r reload   q quit";
            return "1 now   2 later   3 timesheet   4 stats   a write   j k move   space open a week   e change the words   s report   c configure   r reload   q quit";
         }
         color: {
            if (log.error.length > 0)
               return Ink.bad;
            if (log.submission.outcome.length > 0)
               return log.submission.outcomeGood ? Ink.good : Ink.bad;
            return Ink.faint;
         }
         font.family: Ink.face
         font.pixelSize: Ink.small
      }
   }

   // Keyboard first: every key below reaches its action in one press, and the mouse is a second
   // way in rather than the only one.
   //
   // The pages stand inside this item rather than beside it. A list hands the keyboard to itself
   // whenever its model is built again, and a key it does not want climbs to its parents, so the
   // window answers it from up here however far down the keyboard has gone.
   Item {
      id: keys

      anchors.fill: parent
      focus: true

      CalendarPane {
         id: calendar

         anchors.left: parent.left
         anchors.top: parent.top
         anchors.bottom: parent.bottom
         width: 288
         planner: log.planner
      }

      Rectangle {
         id: beforePages

         anchors.left: calendar.right
         anchors.top: parent.top
         anchors.bottom: parent.bottom
         width: 1
         color: Ink.edge
      }

      // The two task pages, the timesheet and the stats take turns at the room beside the calendar.
      Row {
         id: tabs

         anchors.left: beforePages.right
         anchors.leftMargin: 16
         anchors.top: parent.top
         height: Ink.line + 8
         spacing: 24

         Repeater {
            model: [{ name: "now", key: "1" }, { name: "later", key: "2" }, { name: "timesheet", key: "3" }, { name: "stats", key: "4" }]

            Item {
               id: tab

               required property var modelData
               readonly property bool chosen: window.page === tab.modelData.name

               width: tabName.implicitWidth
               height: tabs.height

               Text {
                  id: tabName

                  anchors.verticalCenter: parent.verticalCenter
                  text: tab.modelData.name
                  color: tab.chosen || tabAsked.containsMouse ? Ink.bright : Ink.faint
                  font.family: Ink.face
                  font.pixelSize: Ink.size
               }

               Rectangle {
                  anchors.left: parent.left
                  anchors.right: parent.right
                  anchors.bottom: parent.bottom
                  height: 2
                  color: Ink.lit
                  visible: tab.chosen
               }

               MouseArea {
                  id: tabAsked

                  anchors.fill: parent
                  hoverEnabled: true
                  cursorShape: Qt.PointingHandCursor
                  onClicked: window.page = tab.modelData.name

                  ToolTip.visible: tabAsked.containsMouse
                  ToolTip.delay: 400
                  ToolTip.text: tab.modelData.key
               }
            }
         }
      }

      Rectangle {
         id: underTabs

         anchors.left: beforePages.right
         anchors.right: parent.right
         anchors.top: tabs.bottom
         height: 1
         color: Ink.edge
      }

      SheetView {
         id: sheet

         anchors.left: beforePages.right
         anchors.right: parent.right
         anchors.top: underTabs.bottom
         anchors.bottom: parent.bottom
         visible: window.page === "timesheet"
         controller: log

         onKeyboard: keys.forceActiveFocus()
      }

      StatsView {
         anchors.left: beforePages.right
         anchors.right: parent.right
         anchors.top: underTabs.bottom
         anchors.bottom: parent.bottom
         visible: window.page === "stats"
         sheet: log.sheet
      }

      // A ticked task is logged as done now, under its own tags.
      Repeater {
         model: ["now", "later"]

         TaskPane {
            required property string modelData

            anchors.left: beforePages.right
            anchors.right: parent.right
            anchors.top: underTabs.bottom
            anchors.bottom: parent.bottom
            visible: window.page === modelData
            later: modelData === "later"
            controller: log
            planner: log.planner

            onTicked: function (text) {
               sheet.write(text);
            }
            onFinished: keys.forceActiveFocus()
         }
      }

      Keys.onPressed: function (event) {
         event.accepted = true;

         if (window.page === "timesheet" && sheet.pressed(event.key, event.modifiers))
            return;

         switch (event.key) {
         case Qt.Key_1:
            window.page = "now";
            break;
         case Qt.Key_2:
            window.page = "later";
            break;
         case Qt.Key_3:
            window.page = "timesheet";
            break;
         case Qt.Key_4:
            window.page = "stats";
            break;
         case Qt.Key_C:
            configPanel.begin();
            break;
         case Qt.Key_R:
            log.reload();
            log.planner.refresh();
            break;
         case Qt.Key_A:
            window.page = "timesheet";
            sheet.focusTag();
            break;
         case Qt.Key_Q:
            Qt.quit();
            break;
         default:
            event.accepted = false;
         }
      }
   }

   // The files of a server come after the window is up. Until they have, the page would only show
   // an empty log, so it stands behind a ring that turns until they arrive.
   Rectangle {
      anchors.fill: parent
      color: Ink.page
      visible: log.loading

      MouseArea {
         anchors.fill: parent
      }

      Ring {
         anchors.centerIn: parent
      }
   }

   // The page behind goes quiet while the configuration stands over it, so the panel reads as
   // the thing in hand rather than as a window laid on a working page.
   Rectangle {
      anchors.fill: parent
      color: Ink.page
      opacity: 0.93
      visible: configPanel.visible || sourcePanel.visible

      MouseArea {
         anchors.fill: parent
      }
   }

   // Nothing leaves the machine without this being answered, and it is asked every time.
   Dialog {
      id: ask

      anchors.centerIn: parent
      width: Math.min(parent.width - 160, 520)
      modal: true
      closePolicy: Popup.NoAutoClose
      visible: log.submission.asking
      // The question holds the keyboard while it stands, because the one key that answers it must
      // not also be a key that does something else.
      focus: true

      background: Rectangle {
         color: Ink.panel
         radius: 0
         border.width: 1
         border.color: Ink.edge
      }

      header: Label {
         text: log.submission.askText
         color: Ink.bright
         wrapMode: Text.WordWrap
         padding: 20
         font.family: Ink.face
         font.pixelSize: Ink.size
      }

      footer: Item {
         implicitHeight: 64

         Row {
            anchors.right: parent.right
            anchors.rightMargin: 20
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            Button {
               id: go

               text: "Send it"
               font.family: Ink.face
               font.pixelSize: Ink.size
               font.weight: Font.DemiBold

               background: Rectangle {
                  radius: 0
                  color: go.down ? Qt.darker(Ink.accent, 1.3) : (go.hovered ? Qt.lighter(Ink.accent, 1.25) : Ink.accent)
               }

               palette.buttonText: Ink.bright

               onClicked: log.submission.confirm()

               ToolTip.visible: go.hovered
               ToolTip.text: "return"
               ToolTip.delay: 600
            }

            Button {
               id: stop

               text: "Stop"
               font.family: Ink.face
               font.pixelSize: Ink.size

               background: Rectangle {
                  radius: 0
                  color: stop.down ? Ink.strip : (stop.hovered ? Ink.raised : "transparent")
                  border.width: 1
                  border.color: stop.hovered ? Ink.faint : Ink.edge
               }

               palette.buttonText: Ink.text

               onClicked: log.submission.cancel()

               ToolTip.visible: stop.hovered
               ToolTip.text: "escape"
               ToolTip.delay: 600
            }
         }
      }

      contentItem: Item {
         implicitHeight: 1
         focus: true

         Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
               log.submission.confirm();
            else if (event.key === Qt.Key_Escape)
               log.submission.cancel();
            event.accepted = true;
         }
      }

      onVisibleChanged: {
         if (!ask.visible)
            keys.forceActiveFocus();
      }
   }

   // Until there is a log to read, the window asks where it is and holds nothing else. The mark
   // beside the heading opens it again.
   SourcePanel {
      id: sourcePanel

      anchors.centerIn: parent
      width: Math.min(parent.width - 120, 620)
      visible: !log.ready || sourcePanel.asked
      controller: log

      onClosed: keys.forceActiveFocus()
   }

   ConfigPanel {
      id: configPanel

      anchors.centerIn: parent
      width: Math.min(parent.width - 120, 860)
      height: Math.min(parent.height - 96, 640)
      controller: log

      onClosed: keys.forceActiveFocus()
   }

}
