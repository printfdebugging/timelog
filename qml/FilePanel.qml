// One of the directory's files, as text you can type into. It is a text box that saves: undo,
// redo, selection, select all and the clipboard are the ones TextArea already has, and nothing
// here is written a second time.
//
// The configuration is read before it is written, and where it does not read the panel stays open
// with the text as typed and the file on disk is left alone: one that cannot be read must never
// replace one that can. The task list is free text and takes whatever is typed.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: panel

   required property Controller controller

   // The file in the log directory that the panel is holding.
   property string file: "config.toml"

   property string original: ""
   property string trouble: ""
   property bool troubleIsGood: false
   // Set by the first escape on a panel with changes in it, so the second one means it.
   property bool warned: false

   readonly property bool dirty: area.text !== panel.original

   signal closed

   visible: false
   color: Solarized.base03
   border.width: 1
   border.color: Solarized.base02

   function begin(name) {
      panel.file = name;
      panel.original = panel.controller.fileText(name);
      area.text = panel.original;
      panel.trouble = "";
      panel.troubleIsGood = false;
      panel.warned = false;
      panel.visible = true;
      area.forceActiveFocus();
      area.cursorPosition = 0;
   }

   function save() {
      const said = panel.controller.saveFile(panel.file, area.text);
      if (said.length > 0) {
         panel.trouble = said;
         panel.troubleIsGood = false;
         return;
      }
      panel.original = area.text;
      panel.trouble = "saved, and everything is drawn from it again";
      panel.troubleIsGood = true;
      panel.warned = false;
   }

   function leave() {
      if (panel.dirty && !panel.warned) {
         panel.warned = true;
         panel.troubleIsGood = false;
         panel.trouble = "unsaved changes. escape again to throw them away";
         return;
      }
      panel.visible = false;
      panel.closed();
   }

   Item {
      id: head

      width: parent.width
      height: 32

      Text {
         anchors.left: parent.left
         anchors.leftMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         text: panel.file.toUpperCase() + (panel.dirty ? "   changed" : "")
         color: Solarized.base1
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
         font.bold: true
      }

      Row {
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         spacing: 6

         Stud {
            text: "save"
            key: "^s"
            enabled: panel.dirty
            onTapped: panel.save()
         }

         Stud {
            text: "close"
            key: "esc"
            onTapped: panel.leave()
         }
      }
   }

   ScrollView {
      anchors.top: head.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: foot.top
      anchors.leftMargin: 8
      anchors.rightMargin: 8
      clip: true

      TextArea {
         id: area

         // Undo, redo, select all and the rest come with it, so none of them is written here.
         selectByMouse: true
         wrapMode: TextEdit.NoWrap
         color: Solarized.base0
         selectionColor: Solarized.base02
         selectedTextColor: Solarized.base1
         font.family: Solarized.face
         font.pixelSize: Solarized.size
         background: null

         Keys.onPressed: function (event) {
            if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_S) {
               panel.save();
               event.accepted = true;
            } else if (event.key === Qt.Key_Escape) {
               panel.leave();
               event.accepted = true;
            }
         }
      }
   }

   Item {
      id: foot

      anchors.bottom: parent.bottom
      width: parent.width
      height: 28

      Rectangle {
         width: parent.width
         height: 1
         color: Solarized.base02
      }

      Text {
         anchors.left: parent.left
         anchors.leftMargin: 12
         anchors.right: parent.right
         anchors.rightMargin: 12
         anchors.verticalCenter: parent.verticalCenter
         elide: Text.ElideRight
         text: panel.trouble.length > 0 ? panel.trouble : "ctrl-s writes it, escape closes"
         color: {
            if (panel.trouble.length === 0)
               return Solarized.base01;
            return panel.troubleIsGood ? Solarized.green : Solarized.red;
         }
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
      }
   }
}
