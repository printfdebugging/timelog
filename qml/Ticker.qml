// A box and a word, where the whole of the row is the thing you click.

import QtQuick

Item {
   id: ticker

   property alias text: label.text
   property string key: ""
   property bool on: false

   signal toggled

   implicitWidth: mark.width + 7 + label.implicitWidth + (hint.visible ? hint.implicitWidth + 7 : 0)
   implicitHeight: 24
   width: implicitWidth
   height: implicitHeight

   Rectangle {
      id: mark

      anchors.left: parent.left
      anchors.verticalCenter: parent.verticalCenter
      width: 12
      height: 12
      radius: 2
      color: ticker.on ? Solarized.blue : "transparent"
      border.width: 1
      border.color: ticker.on ? Solarized.blue : Solarized.base01
      antialiasing: false
   }

   Text {
      id: label

      anchors.left: mark.right
      anchors.leftMargin: 7
      anchors.verticalCenter: parent.verticalCenter
      color: reach.containsMouse || ticker.on ? Solarized.base1 : Solarized.base0
      font.family: Solarized.face
      font.pixelSize: Solarized.size - 1
   }

   Text {
      id: hint

      anchors.left: label.right
      anchors.leftMargin: 7
      anchors.verticalCenter: parent.verticalCenter
      visible: ticker.key.length > 0
      text: ticker.key.toUpperCase()
      color: reach.containsMouse ? Solarized.base00 : Solarized.base01
      font.family: Solarized.face
      font.pixelSize: Solarized.size - 1
   }

   MouseArea {
      id: reach

      anchors.fill: parent
      hoverEnabled: true
      onClicked: ticker.toggled()
   }
}
