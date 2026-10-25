// Where the log is, asked for once: the address of a timelog server, or a directory on this machine
// that holds the files. What is chosen is kept, so the window starts there every time after.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: panel

   required property Controller controller

   property string trouble: ""
   readonly property TextField server: serverChoice.field
   readonly property TextField directory: directoryChoice.field

   color: Ink.panel
   border.width: 1
   border.color: Ink.edge
   implicitHeight: column.implicitHeight + 48

   function useServer() {
      panel.trouble = panel.controller.useServer(panel.server.text);
   }

   function useDirectory() {
      panel.trouble = panel.controller.useDirectory(panel.directory.text);
   }

   function begin() {
      if (panel.visible)
         panel.server.forceActiveFocus();
   }

   // The window gives the keyboard to its own keys when it starts, so the field takes it after.
   Component.onCompleted: Qt.callLater(panel.begin)
   onVisibleChanged: panel.begin()

   component Choice: Row {
      id: choice

      required property string name
      required property string hint
      required property string action
      property alias field: words

      signal chosen

      spacing: 12

      Label {
         width: 72
         height: words.height
         verticalAlignment: Text.AlignVCenter
         text: choice.name
         color: Ink.level1
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.weight: Font.DemiBold
      }

      TextField {
         id: words

         width: column.width - 72 - go.width - 2 * choice.spacing
         placeholderText: choice.hint
         font.family: Ink.face
         font.pixelSize: Ink.size
         background: Underline {
            focused: words.activeFocus
         }

         Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
               choice.chosen();
               event.accepted = true;
            }
         }
      }

      Button {
         id: go

         width: 96
         text: choice.action
         font.family: Ink.face
         font.pixelSize: Ink.size

         background: Rectangle {
            radius: 0
            color: go.down ? Ink.strip : (go.hovered ? Ink.raised : "transparent")
            border.width: 1
            border.color: go.hovered ? Ink.faint : Ink.edge
         }

         palette.buttonText: Ink.text

         onClicked: choice.chosen()
      }
   }

   Column {
      id: column

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: parent.top
      anchors.margins: 24
      spacing: 18

      Label {
         text: "where is the log?"
         color: Ink.bright
         font.family: Ink.face
         font.pixelSize: Ink.size + 1
         font.weight: Font.DemiBold
      }

      Choice {
         id: serverChoice

         name: "server"
         hint: "192.168.1.50"
         action: "Connect"
         onChosen: panel.useServer()
      }

      Choice {
         id: directoryChoice

         name: "folder"
         hint: "~/logs, holding config.toml and log.txt"
         action: "Open"
         onChosen: panel.useDirectory()
      }

      Label {
         width: column.width
         wrapMode: Text.Wrap
         text: panel.trouble.length > 0 ? panel.trouble : "chosen once, and kept for every start after"
         color: panel.trouble.length > 0 ? Ink.bad : Ink.faint
         font.family: Ink.face
         font.pixelSize: Ink.small
      }
   }
}
