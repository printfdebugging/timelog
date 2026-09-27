// A row of pills, one of them pressed. Picking one is a single click anywhere on it.
//
// A pill is square-cornered like the box an entry is typed into, and takes a lighter grey for its
// edge than that box does, so a thing you press reads apart from a thing you fill in.

import QtQuick

Row {
   id: pills

   property var names: []
   property int shown: 0

   signal picked(int at)

   spacing: 4

   Repeater {
      model: pills.names

      delegate: Rectangle {
         id: pill

         required property int index
         required property string modelData

         // Sized from its own label, so a long name is never cut and a short one is never padded
         // out to match it.
         width: label.implicitWidth + 20
         height: 24
         color: pills.shown === pill.index ? Solarized.base1 : "transparent"
         border.width: 1
         border.color: pills.shown === pill.index
            ? Solarized.base1
            : (reach.containsMouse ? Solarized.base0 : Solarized.base00)
         antialiasing: false

         Text {
            id: label

            anchors.centerIn: parent
            text: pill.modelData
            color: pills.shown === pill.index ? Solarized.base03 : (reach.containsMouse ? Solarized.base1 : Solarized.base01)
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
         }

         MouseArea {
            id: reach

            anchors.fill: parent
            hoverEnabled: true
            onClicked: pills.picked(pill.index)
         }
      }
   }
}
