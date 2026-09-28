// The one row that writes an entry: what it was, in a word and in a sentence, and the button that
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
   implicitHeight: 96

   // An entry says what was done, so there is nothing to write without words. The tag may be left
   // off; the description may not.
   readonly property bool ready: sentence.text.trim().length > 0

   function take() {
      tag.take();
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

   RowLayout {
      anchors.fill: parent
      anchors.leftMargin: 24
      anchors.rightMargin: 24
      anchors.topMargin: 18
      anchors.bottomMargin: 18
      spacing: 22

      // The date is not a control. An entry is stamped with the moment it is saved, so today is
      // the only day one can be written on.
      ColumnLayout {
         spacing: 6

         Label {
            text: "Date"
            color: Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small
         }

         Label {
            Layout.preferredHeight: tag.height
            verticalAlignment: Text.AlignVCenter
            text: bar.controller.today
            color: Ink.text
            font.family: Ink.figures
            font.pixelSize: Ink.size
         }
      }

      ColumnLayout {
         spacing: 6

         Label {
            text: "Tag"
            color: Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small
         }

         TagField {
            id: tag

            Layout.preferredWidth: 320
            controller: bar.controller

            onAccepted: bar.save()
            onCancelled: bar.dismissed()
            onThrough: sentence.forceActiveFocus()
         }
      }

      ColumnLayout {
         Layout.fillWidth: true
         spacing: 6

         Label {
            text: "Description"
            color: Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small
         }

         TextField {
            id: sentence

            Layout.fillWidth: true
            // A description is a line about what was done, not a document, so it stops where a
            // timesheet field stops.
            maximumLength: 255
            placeholderText: "what you did"
            selectByMouse: true
            font.family: Ink.face
            font.pixelSize: Ink.size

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
      }

      ColumnLayout {
         spacing: 6

         Label {
            text: "Duration"
            color: Ink.faint
            font.family: Ink.face
            font.pixelSize: Ink.small
         }

         Label {
            Layout.preferredHeight: tag.height
            Layout.preferredWidth: 72
            verticalAlignment: Text.AlignVCenter
            text: bar.since
            color: Ink.text
            font.family: Ink.figures
            font.pixelSize: Ink.size + 2
         }
      }

      Button {
         id: keep

         Layout.alignment: Qt.AlignBottom
         Layout.preferredHeight: tag.height
         Layout.preferredWidth: 116
         text: "Save"
         enabled: bar.ready
         // The fill is set here rather than by the style, so it has to be dimmed here as well.
         opacity: bar.ready ? 1 : 0.4
         highlighted: true
         // The one control whose colour is the design rather than the style's business, so it is
         // filled here. Everything else on the row is drawn by the style.
         palette.buttonText: Ink.bright
         palette.brightText: Ink.bright
         font.family: Ink.face
         font.pixelSize: Ink.size
         font.weight: Font.DemiBold

         background: Rectangle {
            radius: 4
            color: keep.down ? Qt.darker(Ink.accent, 1.3) : (keep.hovered ? Qt.lighter(Ink.accent, 1.25) : Ink.accent)
         }

         onClicked: bar.save()

         ToolTip.visible: keep.hovered
         ToolTip.text: "return"
         ToolTip.delay: 600
      }
   }
}
