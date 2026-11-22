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
   // All three are the one colour so the page reads as one buffer of text. The names stay apart so
   // a part of the page can still be told apart again. The ground is the terminal's own, the one
   // the editor's Solarized theme is drawn over, and every other colour is the one that theme gives
   // the same part of its screen.
   readonly property color page: "#00212b"
   readonly property color panel: "#00212b"
   readonly property color strip: "#00212b"
   // The line the cursor or the pointer is on, and the ground of a popup: base02.
   readonly property color raised: "#073642"

   // The line between two panes, the edge of a popup, and the line under a field. The edge is the
   // editor's indent guide, which still shows over a raised ground; the rule is its window split.
   readonly property color edge: "#3d555c"
   readonly property color rule: "#073642"
   // The lines of a grid of figures, only just apart from the ground: base03.
   readonly property color hairline: "#002b36"
   // The wash over a row picked out of a table, the Solarized blue at a tenth of its strength.
   readonly property color picked: "#1a268bd2"

   // What is read, what stands beside it and says what it is, and what is read on the accent:
   // base0, base01 and base1, the editor's code, comments and strings.
   readonly property color text: "#839496"
   readonly property color faint: "#586e75"
   readonly property color bright: "#93a1a1"

   // The headings of the outline the timesheet reads as: a week, and a day under it. Solarized
   // green, and the editor's yellow, a little darker than the canonical #b58900.
   readonly property color level1: "#859900"
   readonly property color level2: "#a88c26"
   // The tags in front of a task: Solarized blue.
   readonly property color tag: "#268bd2"

   // The ground of what is selected, the editor's selection, and the colour of what holds the
   // keyboard or answers a click.
   readonly property color accent: "#004454"
   readonly property color lit: "#2aa198"

   // How a thing that was sent and a thing that was refused are drawn.
   readonly property color good: "#859900"
   readonly property color bad: "#dc322f"

   // The whole window is set in one monospaced face, so it reads as a terminal and every column
   // of times lines up. The face travels inside the binary, so it is there on every machine.
   readonly property string face: "Lilex Nerd Font"
   readonly property string figures: Ink.face

   readonly property int size: 14
   readonly property int small: 12

   // The height of one row of text. Every row of every list on the page is this tall, with the
   // room above and below the letters that makes a run of them easy to read.
   readonly property int line: 28
}
