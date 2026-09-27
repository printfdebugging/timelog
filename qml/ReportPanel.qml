// What would be sent for a stretch of days, over the page that asked for it.
//
// The reader checks this before anything leaves the machine, so the panel shows the report itself
// rather than a summary of it: the same lines the far end is given, the address they would go to,
// and the question that has to be answered before they go.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: panel

   required property Controller controller

   readonly property Submission submission: panel.controller.submission

   signal closed

   visible: panel.submission.open
   color: Ink.panel
   radius: 8
   border.width: 1
   border.color: Ink.edge

   onVisibleChanged: {
      if (panel.visible)
         panel.forceActiveFocus();
      else
         panel.closed();
   }

   function leave() {
      // A question standing is what escape answers first, since a panel that closed under it
      // would leave the reader unsure whether anything went.
      if (panel.submission.asking)
         panel.submission.cancel();
      else
         panel.submission.close();
   }

   Keys.onPressed: function (event) {
      if (event.key === Qt.Key_Escape) {
         panel.leave();
         event.accepted = true;
      } else if (panel.submission.asking && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
         panel.submission.confirm();
         event.accepted = true;
      } else if (event.key === Qt.Key_S && !panel.submission.asking) {
         panel.submission.ask();
         event.accepted = true;
      } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_C) {
         panel.controller.copy(panel.submission.text);
         event.accepted = true;
      }
   }

   Item {
      id: head

      width: parent.width
      height: 56

      // The report itself opens with the category, the days and the address, so the heading says
      // only which days are in hand.
      Label {
         anchors.left: parent.left
         anchors.leftMargin: 20
         anchors.verticalCenter: parent.verticalCenter
         text: panel.submission.periodText
         color: Ink.bright
         font.family: Ink.face
         font.pixelSize: Ink.size + 1
         font.weight: Font.DemiBold
      }

      Row {
         anchors.right: parent.right
         anchors.rightMargin: 16
         anchors.verticalCenter: parent.verticalCenter
         spacing: 8

         Button {
            id: take

            text: "Copy"
            font.family: Ink.face
            font.pixelSize: Ink.size

            background: Rectangle {
               radius: 4
               color: take.down ? Ink.strip : (take.hovered ? Ink.raised : "transparent")
               border.width: 1
               border.color: take.hovered ? Ink.faint : Ink.edge
            }

            palette.buttonText: Ink.text

            onClicked: panel.controller.copy(panel.submission.text)

            ToolTip.visible: take.hovered
            ToolTip.text: "ctrl-c"
            ToolTip.delay: 600
         }

         Button {
            id: post

            text: "Send"
            highlighted: true
            enabled: panel.submission.anythingToSend && !panel.submission.asking
            font.family: Ink.face
            font.pixelSize: Ink.size
            font.weight: Font.DemiBold

            background: Rectangle {
               radius: 4
               color: !post.enabled ? Ink.raised : (post.down ? Qt.darker(Ink.accent, 1.3) : (post.hovered ? Qt.lighter(Ink.accent, 1.25) : Ink.accent))
            }

            palette.buttonText: post.enabled ? Ink.bright : Ink.edge
            palette.brightText: post.enabled ? Ink.bright : Ink.edge

            onClicked: panel.submission.ask()

            ToolTip.visible: post.hovered
            ToolTip.text: "s"
            ToolTip.delay: 600
         }
      }

      Rectangle {
         anchors.left: parent.left
         anchors.right: parent.right
         anchors.bottom: parent.bottom
         anchors.leftMargin: 20
         anchors.rightMargin: 20
         height: 1
         color: Ink.edge
      }
   }

   ScrollView {
      anchors.top: head.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: foot.top
      anchors.leftMargin: 20
      anchors.rightMargin: 12
      anchors.topMargin: 12
      clip: true

      TextArea {
         id: body

         // The lines are read as a column of times against what they were spent on, so this is
         // the one place the figures font is the whole of the text rather than part of it.
         readOnly: true
         selectByMouse: true
         wrapMode: TextEdit.NoWrap
         text: panel.submission.text.length > 0 ? panel.submission.text : "nothing was logged under that in those days"
         color: panel.submission.text.length > 0 ? Ink.text : Ink.faint
         font.family: Ink.figures
         font.pixelSize: Ink.size
         background: null
      }
   }

   Item {
      id: foot

      anchors.bottom: parent.bottom
      width: parent.width
      height: 52

      Rectangle {
         anchors.left: parent.left
         anchors.right: parent.right
         anchors.top: parent.top
         anchors.leftMargin: 20
         anchors.rightMargin: 20
         height: 1
         color: Ink.edge
      }

      Label {
         anchors.left: parent.left
         anchors.leftMargin: 20
         anchors.right: answer.left
         anchors.rightMargin: 16
         anchors.verticalCenter: parent.verticalCenter
         elide: Text.ElideRight
         text: {
            if (panel.submission.outcome.length > 0)
               return panel.submission.outcome;
            if (panel.submission.asking)
               return panel.submission.askText;
            return panel.submission.credentials;
         }
         color: {
            if (panel.submission.outcome.length > 0)
               return panel.submission.outcomeGood ? Ink.good : Ink.bad;
            if (panel.submission.asking)
               return Ink.bright;
            return panel.submission.credentialsInTheFile ? Ink.warn : Ink.faint;
         }
         font.family: Ink.face
         font.pixelSize: Ink.small
      }

      // The question is answered here rather than in a window of its own, because what it is
      // about is on the screen above it.
      Row {
         id: answer

         anchors.right: parent.right
         anchors.rightMargin: 16
         anchors.verticalCenter: parent.verticalCenter
         spacing: 8
         visible: panel.submission.asking

         Button {
            id: go

            text: "Send it"
            highlighted: true
            font.family: Ink.face
            font.pixelSize: Ink.size

            background: Rectangle {
               radius: 4
               color: go.down ? Qt.darker(Ink.accent, 1.3) : (go.hovered ? Qt.lighter(Ink.accent, 1.25) : Ink.accent)
            }

            palette.buttonText: Ink.bright
            palette.brightText: Ink.bright

            onClicked: panel.submission.confirm()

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

            onClicked: panel.submission.cancel()

            ToolTip.visible: stop.hovered
            ToolTip.text: "escape"
            ToolTip.delay: 600
         }
      }
   }
}
