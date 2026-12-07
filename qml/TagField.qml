// The tag of an entry, typed with completion against what the configuration lists.
//
// The letters typed are matched in order anywhere in a tag, with anything between them, so
// "offadm" finds "office: admin". The tags taken before are offered first. Where the one match
// opens with what was typed the rest of it is shown in grey after the cursor and tab takes it;
// where it does not there is no tail to show, so the list is put up instead.

import QtQuick
import QtQuick.Controls
import QtQuick.Window
import Timelog

TextField {
   id: field

   required property Controller controller

   // What was last taken from the list, so taking it does not put the list straight back up.
   property string took: ""

   // The text as it stood before the last change, to tell a deletion from typing.
   property string before: ""

   // What is put after a chain once it is taken. With ": " the next piece of the chain can be
   // typed straight away.
   property string joiner: ""

   // Escape with nothing on offer, and tab with nothing left to complete, which is the way on to
   // the next field.
   signal cancelled
   signal through

   placeholderText: "tag"
   font.family: Ink.face
   font.pixelSize: Ink.size
   selectByMouse: true
   background: Underline {
      focused: field.activeFocus
   }

   function take() {
      field.forceActiveFocus();
      field.cursorPosition = field.text.length;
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
      if (said.length <= field.text.length)
         return "";
      return said.indexOf(field.text) === 0 ? said.substring(field.text.length) : "";
   }

   onTextChanged: {
      const deleted = field.text.length < field.before.length;
      field.before = field.text;
      if (field.text === field.took)
         return;
      // A deletion takes the offer away until something is typed again, so the field shows only
      // the text that is left.
      if (deleted) {
         choices.dismiss();
         return;
      }
      const said = field.text.length > 0 ? field.controller.matchingChains(field.text) : [];
      // The one on offer is held back only where the ghost text can show it, and the ghost shows
      // nothing for a name matched in the middle, so that one goes in the list.
      choices.begin(said, said.length === 1 && said[0].indexOf(field.text) === 0);
   }

   // The ghost is bounded by the field it sits in, so a long tag is cut off at the edge rather
   // than drawn over whatever stands beside the box.
   Label {
      x: field.leftPadding + field.contentWidth
      width: Math.max(0, field.width - x - field.rightPadding)
      anchors.verticalCenter: parent.verticalCenter
      clip: true
      elide: Text.ElideRight
      text: field.ghost()
      color: Ink.faint
      font: field.font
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

      // The field answers return itself, so the key goes no further than the entry it wrote.
      if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
         field.accepted();
         event.accepted = true;
      } else if (event.key === Qt.Key_Escape) {
         // The offer goes first where one is being shown, and the field itself once there is
         // nothing left on the screen to take away.
         if (field.ghost().length > 0)
            choices.dismiss();
         else
            field.cancelled();
         event.accepted = true;
      } else if (event.key === Qt.Key_Tab) {
         const one = field.marked();
         if (one.length > 0) {
            field.controller.rememberChain(one);
            field.took = one + field.joiner;
            field.text = one + field.joiner;
            field.cursorPosition = field.text.length;
            // Nothing is on offer once it has been taken, so the next tab is the way on rather
            // than the same completion again.
            choices.dismiss();
         } else {
            field.through();
         }
         event.accepted = true;
      }
   }

   ChoiceList {
      id: choices

      x: 0
      y: field.height + 2
      least: field.width
      widest: Math.max(field.width, field.Window.width - field.mapToItem(null, 0, 0).x - 24)

      onTaken: function (said) {
         field.controller.rememberChain(said);
         field.took = said + field.joiner;
         field.text = said + field.joiner;
         field.cursorPosition = field.text.length;
         choices.dismiss();
      }
   }
}
