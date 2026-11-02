// Where the log is, asked for once: the address of a timelog server, or a directory on this machine
// that holds the files. What is chosen is kept, so the window starts there every time after. It is
// opened again from the mark in the strip along the top, with the choice as it stands.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: panel

   required property Controller controller

   property string trouble: ""
   // Opened to change a choice already made, rather than to make the first one.
   property bool asked: false
   readonly property TextField server: serverChoice.field
   readonly property TextField directory: directoryChoice.field

   color: Ink.panel
   border.width: 1
   border.color: Ink.edge
   implicitHeight: column.implicitHeight + 48

   signal closed

   function useServer() {
      panel.trouble = panel.controller.useServer(panel.server.text);
      if (panel.trouble.length === 0)
         panel.leave();
   }

   function useDirectory() {
      panel.trouble = panel.controller.useDirectory(panel.directory.text);
      if (panel.trouble.length === 0)
         panel.leave();
   }

   function ask() {
      panel.server.text = panel.controller.server;
      panel.directory.text = panel.controller.chosenDirectory;
      panel.trouble = "";
      panel.asked = true;
   }

   // A first choice has to be made, so only a panel opened again can be closed.
   function leave() {
      if (!panel.controller.ready)
         return;
      panel.asked = false;
      panel.closed();
   }

   function begin() {
      if (!panel.visible)
         return;
      const field = panel.controller.chosenDirectory.length > 0 ? panel.directory : panel.server;
      field.forceActiveFocus();
      field.cursorPosition = field.text.length;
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
         textFormat: Text.PlainText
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
            } else if (event.key === Qt.Key_Escape) {
               panel.leave();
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

         Text {
            x: column.width - width
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            visible: panel.controller.ready
            text: "escape closes"
            color: Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small
         }
      }

      Choice {
         id: serverChoice

         name: "server"
         hint: "me@192.168.1.50, reached over ssh"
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
