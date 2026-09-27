// The bar on a box line, filling the space left between the name and the numbers.

import QtQuick

Item {
   id: meter

   property real share: 0
   property color lit: Solarized.yellow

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
      color: meter.share >= 1 ? Solarized.green : meter.lit
   }
}
