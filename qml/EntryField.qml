// One keystroke, type a chain with completion, press return. Nothing else about writing an entry
// takes a form or a dialog.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: field

   required property Controller controller

   property alias text: input.text
   property string prompt: "entry"
   // What was last taken from the list, so taking it does not put the list straight back up.
   property string took: ""

   signal accepted(string text)
   signal cancelled

   color: Solarized.base02
   border.color: Solarized.blue
   border.width: 1
   implicitHeight: input.implicitHeight + 16
   visible: false

   function begin(withText, withPrompt) {
      field.prompt = withPrompt;
      field.took = "";
      input.text = withText;
      field.visible = true;
      input.forceActiveFocus();
      input.cursorPosition = input.text.length;
      choices.close();
   }

   function finish() {
      choices.close();
      field.visible = false;
      input.text = "";
   }

   // The one the list is on, or the only one there is when the list is holding it back.
   function marked() {
      return choices.opened ? choices.marked() : choices.only();
   }

   // Only the tail of the one marked, and only where it follows what is already typed. A match in
   // the middle of a chain has no tail to show, so nothing is shown rather than something that
   // does not follow from what is on the screen.
   function ghost() {
      const said = field.marked();
      if (said.length <= input.text.length)
         return "";
      return said.indexOf(input.text) === 0 ? said.substring(input.text.length) : "";
   }

   Row {
      anchors.fill: parent
      anchors.leftMargin: 10
      anchors.rightMargin: 10
      spacing: 8

      Text {
         anchors.verticalCenter: parent.verticalCenter
         text: field.prompt + " "
         color: Solarized.blue
         font.family: Solarized.face
         font.pixelSize: Solarized.size
      }

      TextInput {
         id: input

         anchors.verticalCenter: parent.verticalCenter
         width: parent.width - 120
         color: Solarized.base1
         font.family: Solarized.face
         font.pixelSize: Solarized.size
         selectByMouse: true
         selectionColor: Solarized.blue

         onTextChanged: {
            if (!field.visible || input.text === field.took)
               return;
            const said = input.text.length > 0 ? field.controller.matchingChains(input.text) : [];
            // The one on offer is held back only where the ghost text can show it, and the ghost
            // shows nothing for a name matched in the middle, so that one goes in the list.
            choices.begin(said, said.length === 1 && said[0].indexOf(input.text) === 0);
         }

         Text {
            x: input.contentWidth
            anchors.verticalCenter: parent.verticalCenter
            text: field.ghost()
            color: Solarized.base01
            font: input.font
         }

         onAccepted: {
            field.accepted(input.text);
            field.finish();
         }

         Keys.onPressed: function (event) {
            if (choices.opened) {
               if (event.key === Qt.Key_Escape) {
                  choices.dismiss();
                  event.accepted = true;
                  return;
               }
               if (event.key === Qt.Key_Tab || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                  choices.take();
                  event.accepted = true;
                  return;
               }
               if (event.key === Qt.Key_Down) {
                  choices.step(1);
                  event.accepted = true;
                  return;
               }
               if (event.key === Qt.Key_Up) {
                  choices.step(-1);
                  event.accepted = true;
                  return;
               }
            }

            if (event.key === Qt.Key_Escape) {
               // The offer goes first where one is being shown, and the entry itself once there
               // is nothing left on the screen to take away.
               if (field.ghost().length > 0) {
                  choices.dismiss();
               } else {
                  field.cancelled();
                  field.finish();
               }
               event.accepted = true;
            } else if (event.key === Qt.Key_Tab) {
               const one = field.marked();
               if (one.length > 0) {
                  field.took = one;
                  input.text = one;
                  input.cursorPosition = input.text.length;
               }
               event.accepted = true;
            }
         }
      }
   }

   ChoiceList {
      id: choices

      x: 10
      y: -height - 4

      onTaken: function (said) {
         field.took = said;
         input.text = said;
         input.cursorPosition = said.length;
      }
   }
}
