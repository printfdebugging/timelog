// The Solarized dark palette, and the one font the whole page is set in. The name is not Palette,
// because Qt Quick Controls already has a type of that name and it would win here.

pragma Singleton

import QtQuick

QtObject {
   readonly property color base03: "#002b36"
   readonly property color base02: "#073642"
   readonly property color base01: "#586e75"
   readonly property color base00: "#657b83"
   readonly property color base0: "#839496"
   readonly property color base1: "#93a1a1"

   readonly property color yellow: "#b58900"
   readonly property color orange: "#cb4b16"
   readonly property color red: "#dc322f"
   readonly property color magenta: "#d33682"
   readonly property color violet: "#6c71c4"
   readonly property color blue: "#268bd2"
   readonly property color cyan: "#2aa198"
   readonly property color green: "#859900"

   // The names are tried in order, so a machine without the first still gets a monospaced face
   // wide enough for the box-drawing and the glyphs.
   readonly property string face: {
      const wanted = ["JetBrainsMono Nerd Font", "FiraCode Nerd Font", "CaskaydiaCove Nerd Font",
                      "Iosevka Nerd Font", "Symbols Nerd Font", "monospace"];
      const held = Qt.fontFamilies();
      for (let at = 0; at < wanted.length; ++at)
         if (held.indexOf(wanted[at]) >= 0) return wanted[at];
      return "monospace";
   }

   readonly property int size: 13

   // The accents above, in the order that keeps one series next to another apart. Past the eighth
   // the same eight come round darkened, and past the sixteenth lifted, so every colour a chart
   // draws is one of the accents this file already holds rather than a new value of its own.
   readonly property var ring: [orange, blue, yellow, magenta, cyan, red, green, violet]

   // A row the depth in hand gives no band of its own takes a grey that is none of the accents,
   // so a filled box still reads as switched on without claiming a colour on the chart.
   function seriesColour(at) {
      if (at < 0)
         return base00;
      const base = ring[at % ring.length];
      const round = Math.floor(at / ring.length) % 3;
      if (round === 0)
         return base;
      if (round === 1)
         return Qt.darker(base, 1.35);
      return Qt.hsva(base.hsvHue, base.hsvSaturation * 0.5, Math.min(1, base.hsvValue * 1.15), 1);
   }

   // Green exists only to make the red legible, so a box that has had its time is the one thing
   // drawn in it and everything unremarkable stays grey.
   function levelColour(share) {
      if (share < 0) return base01;
      if (share >= 0.95) return green;
      if (share >= 0.7) return cyan;
      if (share >= 0.4) return yellow;
      return orange;
   }
}
