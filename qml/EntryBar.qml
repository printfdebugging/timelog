// The one row that writes an entry: what it was, in a word and in a sentence, and the button that
// puts it on the end of the log.
//
// An entry is stamped with the moment it is saved, so there is no date to pick and no length to
// type. The duration is the gap between the last stamp and now, counting up while the row sits
// there, which is what the entry is about to be worth.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: bar

   required property Controller controller

   readonly property int caption: 12

   property string since: "00:00"

   signal saved
   signal dismissed

   implicitHeight: 62

   function take() {
      tag.take();
   }

   function save() {
      const words = sentence.text.trim();
      const name = tag.text.trim();
      if (words.length === 0 && name.length === 0)
         return;

      const whole = name.length === 0 ? words : (words.length === 0 ? name : name + ": " + words);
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
      color: Solarized.base02
   }

   Row {
      anchors.fill: parent
      anchors.leftMargin: 12
      anchors.rightMargin: 12
      anchors.topMargin: 8
      anchors.bottomMargin: 10
      spacing: 14

      // The date is not a control. An entry is stamped with the moment it is saved, so today is
      // the only day one can be written on.
      Column {
         id: when

         spacing: 4

         Text {
            text: "Date"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }

         Text {
            height: 26
            verticalAlignment: Text.AlignVCenter
            text: bar.controller.today + "  today"
            color: Solarized.base0
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }
      }

      Column {
         id: named

         spacing: 4

         Text {
            text: "Tag"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }

         TagField {
            id: tag

            width: 200
            controller: bar.controller

            onAccepted: bar.save()
            onCancelled: bar.dismissed()
            onThrough: sentence.forceActiveFocus()
         }
      }

      Column {
         id: said

         spacing: 4

         Text {
            text: "Description"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }

         Rectangle {
            width: Math.max(120, bar.width - 24 - when.width - named.width - length.width - button.width - 14 * 4)
            height: 26
            color: Solarized.base03
            border.width: 1
            border.color: sentence.activeFocus ? Solarized.blue : Solarized.base01
            antialiasing: false

            TextInput {
               id: sentence

               anchors.fill: parent
               anchors.leftMargin: 8
               anchors.rightMargin: 8
               verticalAlignment: TextInput.AlignVCenter
               clip: true
               // A description is a line about what was done, not a document, so it stops where a
               // timesheet field stops.
               maximumLength: 255
               color: Solarized.base1
               font.family: Solarized.face
               font.pixelSize: Solarized.size
               selectByMouse: true
               selectionColor: Solarized.blue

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

            Text {
               anchors.left: parent.left
               anchors.leftMargin: 8
               anchors.verticalCenter: parent.verticalCenter
               visible: sentence.text.length === 0
               text: "what you did"
               color: Solarized.base01
               font.family: Solarized.face
               font.pixelSize: Solarized.size
            }
         }
      }

      Column {
         id: length

         spacing: 4

         Text {
            text: "Duration"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }

         Text {
            width: 90
            height: 26
            verticalAlignment: Text.AlignVCenter
            text: bar.since
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }
      }

      Column {
         id: button

         spacing: 4

         Text {
            text: " "
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }

         Stud {
            text: "save"
            key: "ret"
            least: 76
            onTapped: bar.save()
         }
      }
   }
}
