// The two lines that write an entry: what it was, in a word and in a sentence, and the button that
// puts it on the end of the log.
//
// An entry is stamped with the moment it is saved, so there is no date to pick and no length to
// type. The duration is the gap between the last stamp and now, counting up while the row sits
// there, which is what the entry is about to be worth.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Timelog

Rectangle {
   id: bar

   required property Controller controller

   property string since: "00:00"

   signal saved
   signal dismissed

   color: Ink.page
   implicitHeight: 2 * Ink.line + 28

   // An entry says what was done, so there is nothing to write without words. The tag may be left
   // off; the description may not.
   readonly property bool ready: sentence.text.trim().length > 0

   function take() {
      tag.take();
   }

   // Splits a chain at its last colon and space: what stands before it goes in the tag field and
   // what follows it in the description, with the keyboard at the end of the description.
   // "office: cool: review the patch" becomes "office: cool" and "review the patch". A chain with
   // no colon and space is a description on its own.
   function begin(chain) {
      const at = chain.lastIndexOf(": ");
      const name = at < 0 ? "" : chain.substring(0, at).trim();
      const words = at < 0 ? chain.trim() : chain.substring(at + 2).trim();
      tag.took = name;
      tag.text = name;
      sentence.text = words;
      sentence.forceActiveFocus();
      sentence.cursorPosition = sentence.text.length;
   }

   function save() {
      if (!bar.ready)
         return;

      const words = sentence.text.trim();
      const name = tag.text.trim();
      const whole = name.length === 0 ? words : name + ": " + words;
      if (bar.controller.addEntry(whole)) {
         // The tag is kept, because the next entry is usually more of the same, and the words are
         // not.
         sentence.text = "";
         bar.tick();
         bar.saved();
      }
   }

   function tick() {
      bar.since = bar.controller.sinceText();
   }

   Timer {
      interval: 5000
      running: true
      repeat: true
      onTriggered: bar.tick()
   }

   Component.onCompleted: bar.tick()

   Connections {
      target: bar.controller

      function onChanged() {
         bar.tick();
      }
   }

   Rectangle {
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      height: 1
      color: Ink.rule
   }

   // Two lines, each opening with a word that says what goes on it, the way an editor asks for
   // something at the bottom of its window. The tag and the day go on the first, and what was done,
   // what it is worth and the button that writes it on the second.
   // What stands at the right of each line is the same width on both, so the two fields under
   // the prompts start and end in the same columns.
   readonly property int tail: 170

   component Prompt: Label {
      Layout.preferredWidth: 48
      Layout.preferredHeight: Ink.line
      verticalAlignment: Text.AlignVCenter
      color: Ink.faint
      font.family: Ink.face
      font.pixelSize: Ink.size
   }

   ColumnLayout {
      anchors.fill: parent
      anchors.leftMargin: 24
      anchors.rightMargin: 24
      anchors.topMargin: 12
      anchors.bottomMargin: 14
      spacing: 2

      RowLayout {
         spacing: 12

         Prompt {
            text: "tag"
         }

         TagField {
            id: tag

            Layout.fillWidth: true
            Layout.preferredHeight: Ink.line
            controller: bar.controller
            placeholderText: "category: task"

            onAccepted: bar.save()
            onCancelled: bar.dismissed()
            onThrough: sentence.forceActiveFocus()
         }

         // The date is not a control. An entry is stamped with the moment it is saved, so today
         // is the only day one can be written on.
         Label {
            Layout.preferredWidth: bar.tail
            Layout.preferredHeight: Ink.line
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: bar.controller.today
            color: Ink.faint
            font.family: Ink.figures
            font.pixelSize: Ink.size
         }
      }

      RowLayout {
         spacing: 12

         Prompt {
            text: "desc"
         }

         TextField {
            id: sentence

            Layout.fillWidth: true
            Layout.preferredHeight: Ink.line
            // A description is a line about what was done, not a document, so it stops where a
            // timesheet field stops.
            maximumLength: 255
            placeholderText: "what you did"
            selectByMouse: true
            font.family: Ink.face
            font.pixelSize: Ink.size
            background: Underline {
               focused: sentence.activeFocus
            }

            // The field answers return itself, so the key goes no further than the entry it
            // wrote.
            Keys.onPressed: function (event) {
               if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                  bar.save();
                  event.accepted = true;
               } else if (event.key === Qt.Key_Escape) {
                  bar.dismissed();
                  event.accepted = true;
               }
            }
         }

         // What the entry is about to be worth: the gap from the last stamp to now.
         Label {
            Layout.preferredWidth: bar.tail - keep.width - 12
            Layout.preferredHeight: Ink.line
            horizontalAlignment: Text.AlignRight
            verticalAlignment: Text.AlignVCenter
            text: bar.since
            color: Ink.text
            font.family: Ink.figures
            font.pixelSize: Ink.size
         }

         Button {
            id: keep

            Layout.preferredHeight: Ink.line
            text: "[save]"
            enabled: bar.ready
            // The fill is set here rather than by the style, so it has to be dimmed here as well.
            opacity: bar.ready ? 1 : 0.4
            highlighted: true
            // A button is a word in brackets, the way a text editor draws one, and it lights
            // under the pointer.
            palette.buttonText: keep.hovered ? Ink.bright : Ink.lit
            palette.brightText: keep.hovered ? Ink.bright : Ink.lit
            font.family: Ink.face
            font.pixelSize: Ink.size
            font.weight: Font.DemiBold

            background: Rectangle {
               color: keep.down ? Ink.accent : (keep.hovered ? Ink.raised : "transparent")
            }

            onClicked: bar.save()

            ToolTip.visible: keep.hovered
            ToolTip.text: "return"
            ToolTip.delay: 600
         }
      }
   }
}
