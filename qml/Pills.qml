// A row of pills, one of them pressed. Picking one is a single click anywhere on it.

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

         radius: height / 2
         height: 24
         width: label.implicitWidth + 22
         color: pills.shown === pill.index ? Solarized.base1 : "transparent"
         border.width: 1
         border.color: pills.shown === pill.index ? Solarized.base1 : Solarized.base02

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
