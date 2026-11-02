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
   //
   // All three are the one colour, black, so the page reads as one buffer of text. The names stay
   // apart so a part of the page can still be told apart again. The text is the terminal's own.
   // The other colours are the ones the editor's Solarized theme gives the same parts of its
   // screen.
   readonly property color page: "#000000"
   readonly property color panel: "#000000"
   readonly property color strip: "#000000"
   // The line the cursor or the pointer is on, and the ground of a popup.
   readonly property color raised: "#242526"

   // The line between two panes, the edge of a popup, and the line under a field.
   readonly property color edge: "#2c3036"
   readonly property color rule: "#2c3036"

   // What is read, what stands beside it and says what it is, and what is read on the accent.
   readonly property color text: "#a0a6ad"
   readonly property color faint: "#6e757d"
   readonly property color bright: "#bbbebf"

   // The headings of the outline the timesheet reads as: a week, and a day under it.
   readonly property color level1: "#6a9fb5"
   readonly property color level2: "#cfa45c"
   // The tags in front of a task, quieter than either heading.
   readonly property color tag: "#9a94c4"

   // The ground of what is selected, and the colour of what holds the keyboard or answers a
   // click.
   readonly property color accent: "#2d3a47"
   readonly property color lit: "#2aa198"

   // How a thing that was sent, a thing that was refused and a thing worth a second look are
   // drawn.
   readonly property color good: "#859900"
   readonly property color bad: "#dc322f"
   readonly property color warn: "#b58900"

   // The whole window is set in one monospaced face, so it reads as a terminal and every column
   // of times lines up. The names are tried in order.
   readonly property string face: Ink.pick(["Lilex Nerd Font", "JetBrainsMono Nerd Font", "Adwaita Mono", "Liberation Mono", "monospace"])
   readonly property string figures: Ink.face

   function pick(wanted) {
      const held = Qt.fontFamilies();
      for (let at = 0; at < wanted.length; ++at)
         if (held.indexOf(wanted[at]) >= 0) return wanted[at];
      return wanted[wanted.length - 1];
   }

   readonly property int size: 14
   readonly property int small: 12

   // The height of one row of text. Every row of every list on the page is this tall, with the
   // room above and below the letters that makes a run of them easy to read.
   readonly property int line: 28

   // The colours the events of each calendar file are marked with, in the order the files are
   // named. A file past the end of the list takes the colours over again from the start.
   readonly property var sources: ["#268bd2", "#6c71c4", "#859900", "#b58900", "#d33682"]

   function source(index) {
      return Ink.sources[index % Ink.sources.length];
   }
}
