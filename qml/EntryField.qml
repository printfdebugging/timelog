// One keystroke, type a chain with completion, press return. Nothing else about writing an entry
// takes a form or a dialog.

import QtQuick
import QtQuick.Controls

Rectangle {
   id: field

   property alias text: input.text
   property string prompt: "entry"
   property var chains: []

   signal accepted(string text)
   signal cancelled

   color: Solarized.base02
   border.color: Solarized.blue
   border.width: 1
   implicitHeight: input.implicitHeight + 16
   visible: false

   function begin(withText, withPrompt) {
      prompt = withPrompt;
      input.text = withText;
      visible = true;
      input.forceActiveFocus();
      input.cursorPosition = input.text.length;
   }

   function finish() {
      visible = false;
      input.text = "";
   }

   // The longest chain that starts with what has been typed, and nothing where none does.
   function completion() {
      const typed = input.text;
      if (typed.length === 0)
         return "";
      for (let at = 0; at < chains.length; ++at)
         if (chains[at].length > typed.length && chains[at].indexOf(typed) === 0)
            return chains[at];
      return "";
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

         Text {
            // The rest of the matching chain sits behind the cursor as grey text, so the tab key
            // has something visible to take.
            x: input.contentWidth
            anchors.verticalCenter: parent.verticalCenter
            text: field.completion().substring(input.text.length)
            color: Solarized.base01
            font: input.font
         }

         onAccepted: {
            field.accepted(input.text);
            field.finish();
         }

         Keys.onPressed: function (event) {
            if (event.key === Qt.Key_Escape) {
               field.cancelled();
               field.finish();
               event.accepted = true;
            } else if (event.key === Qt.Key_Tab) {
               const held = field.completion();
               if (held.length > 0) {
                  input.text = held;
                  input.cursorPosition = held.length;
               }
               event.accepted = true;
            }
         }
      }
   }
}
