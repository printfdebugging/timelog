// A small square button, for the ones that sit beside a slider or a heading.

import QtQuick

Rectangle {
   id: stud

   property alias text: label.text
   property int wide: 26

   signal tapped

   width: stud.wide
   height: 24
   radius: 4
   color: reach.pressed ? Solarized.base02 : "transparent"
   border.width: 1
   border.color: reach.containsMouse ? Solarized.base00 : Solarized.base02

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
