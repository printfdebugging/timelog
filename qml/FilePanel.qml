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

   // The file in the log directory that the panel is holding, and what has been typed into each
   // of the files it has held, so switching between them does not throw the typing away and the
   // plan can still complete against a configuration that has not been saved.
   property string file: "config.toml"
   property var held: ({})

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
      if (panel.visible && panel.file.length > 0)
         panel.held[panel.file] = area.text;
      panel.file = name;
      panel.original = panel.controller.fileText(name);
      area.text = panel.held[name] !== undefined ? panel.held[name] : panel.original;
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
      delete panel.held[panel.file];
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
      panel.held[panel.file] = area.text;
      panel.visible = false;
      panel.closed();
   }

   // The line the cursor is on, and how far along it the cursor is.
   function lineNow() {
      const at = area.cursorPosition;
      const opened = area.text.lastIndexOf("\n", at - 1) + 1;
      let closed = area.text.indexOf("\n", at);
      if (closed < 0)
         closed = area.text.length;
      return {
         "text": area.text.substring(opened, closed),
         "at": at - opened,
         "opened": opened
      };
   }

   // Return at the end of a task line opens the next one already boxed, the way a list does in an
   // editor. A box with nothing written after it is the end of the list, so the line is emptied
   // instead and the next one starts bare.
   function openLine() {
      const line = panel.lineNow();
      const box = /^(\s*)-\s*\[([^\]]*)\]\s?(.*)$/.exec(line.text);

      if (!box || line.at < line.text.length) {
         area.insert(area.cursorPosition, "\n");
         return;
      }

      if (box[3].trim().length === 0) {
         area.remove(line.opened, line.opened + line.text.length);
         area.insert(area.cursorPosition, "\n");
         return;
      }

      area.insert(area.cursorPosition, "\n" + box[1] + "- [ ] ");
   }

   // Offered only when it is asked for, so it is never in the way of typing.
   function offer() {
      if (panel.file !== "tasks.txt")
         return;
      const line = panel.lineNow();
      const said = panel.controller.taskCompletion(line.text, line.at, panel.held["config.toml"] !== undefined ? panel.held["config.toml"] : "");
      choices.replaces = {
         "from": line.opened + said.from,
         "length": said.length
      };
      // A list of one is not a choice, and the panel has no ghost text to hold it in, so the one
      // goes where the cursor is and no list is put up at all.
      if (said.choices.length === 1) {
         choices.taken(said.choices[0]);
         return;
      }

      choices.x = Math.min(area.cursorRectangle.x + 8, panel.width - choices.width - 8);
      choices.y = Math.min(area.cursorRectangle.y + area.cursorRectangle.height + head.height + 4, panel.height - choices.height - 40);
      choices.begin(said.choices, false);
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

         // Nothing here is a text editor of its own: undo, redo, selection, select all and the
         // clipboard are whatever TextArea already binds. These are the save, the close, and the
         // keys that only mean anything while a list of choices is up.
         Keys.onPressed: function (event) {
            if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Space) {
               panel.offer();
               event.accepted = true;
               return;
            }
            if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_S) {
               panel.save();
               event.accepted = true;
               return;
            }

            if (choices.opened) {
               if (event.key === Qt.Key_Escape) {
                  choices.close();
                  event.accepted = true;
               } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Tab) {
                  choices.take();
                  event.accepted = true;
               } else if (event.key === Qt.Key_Down) {
                  choices.step(1);
                  event.accepted = true;
               } else if (event.key === Qt.Key_Up) {
                  choices.step(-1);
                  event.accepted = true;
               } else {
                  // Anything else is typing, and typing puts the list away rather than filtering
                  // it under the hand.
                  choices.close();
               }
               return;
            }

            if (panel.file === "tasks.txt" && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
               panel.openLine();
               event.accepted = true;
               return;
            }

            if (event.key === Qt.Key_Escape) {
               panel.leave();
               event.accepted = true;
            }
         }
      }
   }

   // The choices, over the text and never in front of the line being typed on.
   ChoiceList {
      id: choices

      property var replaces: ({
            "from": 0,
            "length": 0
         })

      onTaken: function (said) {
         area.remove(choices.replaces.from, choices.replaces.from + choices.replaces.length);
         area.insert(choices.replaces.from, said);
         area.forceActiveFocus();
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
         text: {
            if (panel.trouble.length > 0)
               return panel.trouble;
            if (panel.file === "tasks.txt")
               return "ctrl-space completes, ctrl-s writes it, escape closes";
            return "ctrl-s writes it, escape closes";
         }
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
