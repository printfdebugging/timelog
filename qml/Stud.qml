// A small button, for the ones that sit beside a slider or a heading. Square-cornered and edged
// like a pill, because it is the same kind of thing.

import QtQuick

Rectangle {
   id: stud

   property alias text: label.text
   property int least: 26

   signal tapped

   width: Math.max(stud.least, label.implicitWidth + 16)
   height: 24
   color: reach.pressed ? Solarized.base02 : "transparent"
   border.width: 1
   border.color: reach.containsMouse || reach.pressed ? Solarized.base0 : Solarized.base00
   antialiasing: false

   Text {
      id: label

      anchors.centerIn: parent
      color: reach.containsMouse ? Solarized.base1 : Solarized.base01
      font.family: Solarized.face
      font.pixelSize: Solarized.size - 1
   }

   MouseArea {
      id: reach

      anchors.fill: parent
      hoverEnabled: true
      onClicked: stud.tapped()
   }
}
