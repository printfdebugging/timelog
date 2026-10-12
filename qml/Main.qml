// The window: the timesheet, the row that writes an entry, and the panels that open over them.

import QtQuick
import QtQuick.Controls
import Timelog

ApplicationWindow {
   id: window

   property alias controller: sheet.controller

   width: 1060
   height: 780
   visible: true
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
   palette.dark: Ink.panel
   palette.light: Ink.edge
   palette.shadow: Ink.page
   palette.toolTipBase: Ink.raised
   palette.toolTipText: Ink.text

   Controller {
      id: log
   }

   header: Rectangle {
      height: 52
      color: Ink.raised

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
         text: "Timelog"
         color: Ink.text
         font.family: Ink.face
         font.pixelSize: Ink.size + 3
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
            onClicked: sheet.totalsOfLog(whole)
         }
      }
   }

   Rectangle {
      id: bar

      anchors.bottom: parent.bottom
      width: parent.width
      height: 32
      color: Ink.raised

      Rectangle {
         width: parent.width
         height: 1
         color: Ink.edge
      }

      Text {
         id: keyList

         anchors.left: parent.left
         anchors.leftMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         text: {
            if (log.error.length > 0)
               return log.error;
            // What came back from a submission is said here, where the window says everything
            // else it has to say, and stands until the next one is asked for.
            if (log.submission.outcome.length > 0)
               return log.submission.outcome;
            return "a write   j k move   space open a week   e change the words   s report   c configure   r reload   q quit";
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

      Text {
         // A long path is cut in the middle rather than allowed to run over the keys, which keeps
         // the start of the directory and the name of it both readable.
         anchors.left: keyList.right
         anchors.leftMargin: 24
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         horizontalAlignment: Text.AlignRight
         elide: Text.ElideMiddle
         text: log.directory
         color: Ink.edge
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

      SheetView {
         id: sheet

         anchors.fill: parent
         anchors.bottomMargin: bar.height
         controller: log

         onKeyboard: keys.forceActiveFocus()
      }

      Keys.onPressed: function (event) {
         event.accepted = true;

         if (sheet.pressed(event.key, event.modifiers))
            return;

         switch (event.key) {
         case Qt.Key_C:
            configPanel.begin();
            break;
         case Qt.Key_R:
            log.reload();
            break;
         case Qt.Key_A:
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

   // The page behind goes quiet while the configuration stands over it, so the panel reads as
   // the thing in hand rather than as a window laid on a working page.
   Rectangle {
      anchors.fill: parent
      color: Ink.page
      opacity: 0.93
      visible: configPanel.visible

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
         radius: 8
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
                  radius: 4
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
                  radius: 4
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

   ConfigPanel {
      id: configPanel

      anchors.centerIn: parent
      width: Math.min(parent.width - 120, 860)
      height: Math.min(parent.height - 96, 640)
      controller: log

      onClosed: keys.forceActiveFocus()
   }

}
