// config.toml, as text you can type into. It is a text box that saves: undo, redo, selection,
// select all and the clipboard are the ones TextArea already has, and nothing here is written a
// second time.
//
// The file is read before it is written, and where it does not read the panel stays open with the
// text as typed and the file on disk is left alone: a configuration that cannot be read must
// never replace one that can.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: panel

   required property Controller controller

   property string original: ""
   property string trouble: ""
   property bool troubleIsGood: false
   // Set by the first escape on a panel with changes in it, so the second one means it.
   property bool warned: false

   readonly property bool dirty: area.text !== panel.original

   signal closed

   visible: false
   color: Ink.panel
   radius: 0
   border.width: 1
   border.color: Ink.edge

   function begin() {
      panel.original = panel.controller.configText();
      area.text = panel.original;
      panel.trouble = "";
      panel.troubleIsGood = false;
      panel.warned = false;
      panel.visible = true;
      area.forceActiveFocus();
      area.cursorPosition = 0;
   }

   function save() {
      const said = panel.controller.saveConfig(area.text);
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
      height: 56

      Label {
         anchors.left: parent.left
         anchors.leftMargin: 20
         anchors.verticalCenter: parent.verticalCenter
         text: "config.toml" + (panel.dirty ? "   changed" : "")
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
            id: keep

            text: "Save"
            enabled: panel.dirty
            highlighted: true
            font.family: Ink.face
            font.pixelSize: Ink.size
            font.weight: Font.DemiBold

            background: Rectangle {
               radius: 0
               color: !keep.enabled ? Ink.raised : (keep.down ? Qt.darker(Ink.accent, 1.3) : (keep.hovered ? Qt.lighter(Ink.accent, 1.25) : Ink.accent))
            }

            palette.buttonText: keep.enabled ? Ink.bright : Ink.edge
            palette.brightText: keep.enabled ? Ink.bright : Ink.edge

            onClicked: panel.save()

            ToolTip.visible: keep.hovered
            ToolTip.text: "ctrl-s"
            ToolTip.delay: 600
         }

         Button {
            id: shut

            text: "Close"
            font.family: Ink.face
            font.pixelSize: Ink.size

            background: Rectangle {
               radius: 0
               color: shut.down ? Ink.strip : (shut.hovered ? Ink.raised : "transparent")
               border.width: 1
               border.color: shut.hovered ? Ink.faint : Ink.edge
            }

            palette.buttonText: Ink.text

            onClicked: panel.leave()

            ToolTip.visible: shut.hovered
            ToolTip.text: "escape"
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
         id: area

         // Undo, redo, select all and the rest come with it, so none of them is written here.
         selectByMouse: true
         wrapMode: TextEdit.NoWrap
         color: Ink.text
         font.family: Ink.figures
         font.pixelSize: Ink.size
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
         anchors.right: parent.right
         anchors.rightMargin: 20
         anchors.verticalCenter: parent.verticalCenter
         elide: Text.ElideRight
         textFormat: Text.PlainText
         text: panel.trouble.length > 0 ? panel.trouble : "ctrl-s writes it, escape closes"
         color: {
            if (panel.trouble.length === 0)
               return Ink.faint;
            return panel.troubleIsGood ? Ink.good : Ink.bad;
         }
         font.family: Ink.face
         font.pixelSize: Ink.small
      }
   }
}
