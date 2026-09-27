// The colours the window is drawn with, and the two faces it is set in.
//
// Each colour is named for what it is for rather than for what it is, so a page asks for the
// ground a panel stands on rather than for a grey, and one file decides what that grey is. The
// name is not Palette, because Qt Quick Controls already has a type of that name and it would win
// here.

pragma Singleton

import QtQuick

QtObject {
   // The ground the window stands on, the ground a panel makes for itself over it, and the strip
   // a heading sits in inside one.
   readonly property color page: "#1b1e1f"
   readonly property color panel: "#181a1b"
   readonly property color strip: "#1e2021"
   // A row the pointer is over, and the bar along the top.
   readonly property color raised: "#232627"

   // The line between two rows, and the line under a field.
   readonly property color edge: "#3e4446"
   readonly property color rule: "#4b4842"

   // What is read, what stands beside it and says what it is, and what is read on the accent.
   readonly property color text: "#cdcbc9"
   readonly property color faint: "#969694"
   readonly property color bright: "#e8e6e3"

   // The button that does the thing, and the same colour where it has to be read on the page
   // rather than filled with.
   readonly property color accent: "#4a2169"
   readonly property color lit: "#af7cd6"

   // How a thing that was sent, a thing that was refused and a thing worth a second look are
   // drawn. These are the one part of the palette not taken from the page it was drawn after,
   // which carries nothing of the kind.
   readonly property color good: "#7fb069"
   readonly property color bad: "#d9706e"
   readonly property color warn: "#cfa45c"

   // Prose is set in a proportional face and figures in a monospaced one, so a column of times
   // lines up and a sentence does not read as a table. The names are tried in order.
   readonly property string face: Ink.pick(["Adwaita Sans", "Noto Sans", "Liberation Sans", "sans-serif"])
   readonly property string figures: Ink.pick(["JetBrainsMono Nerd Font", "FiraCode Nerd Font", "Adwaita Mono", "Liberation Mono", "monospace"])

   function pick(wanted) {
      const held = Qt.fontFamilies();
      for (let at = 0; at < wanted.length; ++at)
         if (held.indexOf(wanted[at]) >= 0) return wanted[at];
      return wanted[wanted.length - 1];
   }

   readonly property int size: 14
   readonly property int small: 12
}
