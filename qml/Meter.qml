// The bar on a box line, filling the space left between the name and the numbers.

import QtQuick

Item {
   id: meter

   property real share: 0
   property color lit: Solarized.yellow
   // What a full bar is drawn in. On a page where the longest row is full by construction, being
   // the longest says nothing, so that page hands in the colour it uses for everything else.
   property color full: Solarized.green

   implicitHeight: 3

   Rectangle {
      anchors.fill: parent
      radius: height / 2
      color: Solarized.base02
   }

   Rectangle {
      height: parent.height
      width: Math.max(0, Math.min(1, meter.share)) * parent.width
      radius: height / 2
      color: meter.share >= 1 ? meter.full : meter.lit
   }
}
