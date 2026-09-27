// The tag of an entry, typed with completion against what the configuration lists.
//
// What is typed is matched anywhere in a tag rather than only at its start. Where the one match
// opens with what was typed the rest of it is shown in grey after the cursor and tab takes it;
// where it does not there is no tail to show, so the list is put up instead.

import QtQuick
import QtQuick.Controls
import Timelog

Rectangle {
   id: field

   required property Controller controller

   property alias text: input.text
   // What was last taken from the list, so taking it does not put the list straight back up.
   property string took: ""

   signal accepted
   signal cancelled
   // Tab with nothing left to complete, which is the way on to the next field.
   signal through

   color: Solarized.base03
   border.color: input.activeFocus ? Solarized.blue : Solarized.base01
   border.width: 1
   implicitHeight: 26
   antialiasing: false

   function take() {
      input.forceActiveFocus();
      input.cursorPosition = input.text.length;
   }

   function clear() {
      field.took = "";
      input.text = "";
      choices.dismiss();
   }

   // The one the list is on, or the only one there is when the list is holding it back.
   function marked() {
      return choices.opened ? choices.marked() : choices.only();
   }

   // Only the tail of the one marked, and only where it follows what is already typed. A match in
   // the middle of a tag has no tail to show, so nothing is shown rather than something that does
   // not follow from what is on the screen.
   function ghost() {
      const said = field.marked();
      if (said.length <= input.text.length)
         return "";
      return said.indexOf(input.text) === 0 ? said.substring(input.text.length) : "";
   }

   TextInput {
      id: input

      anchors.fill: parent
      anchors.leftMargin: 8
      anchors.rightMargin: 8
      verticalAlignment: TextInput.AlignVCenter
      clip: true
      color: Solarized.base1
      font.family: Solarized.face
      font.pixelSize: Solarized.size
      selectByMouse: true
      selectionColor: Solarized.blue

      onTextChanged: {
         if (input.text === field.took)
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
            // The offer goes first where one is being shown, and the field itself once there is
            // nothing left on the screen to take away.
            if (field.ghost().length > 0) {
               choices.dismiss();
            } else {
               field.cancelled();
            }
            event.accepted = true;
         } else if (event.key === Qt.Key_Tab) {
            const one = field.marked();
            if (one.length > 0) {
               field.took = one;
               input.text = one;
               input.cursorPosition = input.text.length;
               // Nothing is on offer once it has been taken, so the next tab is the way on rather
               // than the same completion again.
               choices.dismiss();
            } else {
               field.through();
            }
            event.accepted = true;
         } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            field.accepted();
            event.accepted = true;
         }
      }
   }

   ChoiceList {
      id: choices

      x: 0
      y: field.height + 2

      onTaken: function (said) {
         field.took = said;
         input.text = said;
         input.cursorPosition = said.length;
         choices.dismiss();
      }
   }
}
