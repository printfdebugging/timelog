// A small button. Square-cornered and edged like a pill, because it is the same kind of thing.
//
// The key that works it is printed at the end of the label in a dimmer tone, so the page says what
// it can do without anyone reading about it first. A button given no key looks as it did before
// there were any.

import QtQuick

Rectangle {
   id: stud

   property alias text: label.text
   property string key: ""
   property int least: 26

   signal tapped

   // A button whose whole name is its key would print it twice, so it prints it once.
   readonly property string hint: stud.key === label.text ? "" : stud.key.toUpperCase()

   width: Math.max(stud.least, body.implicitWidth + 16)
   height: 24
   color: reach.pressed ? Solarized.base02 : "transparent"
   border.width: 1
   // A button with nothing to do keeps its place and drops to the dimmest of the greys, so the row
   // does not move when it comes back.
   border.color: !stud.enabled ? Solarized.base02 : (reach.containsMouse || reach.pressed ? Solarized.base0 : Solarized.base00)
   antialiasing: false

   Row {
      id: body

      anchors.centerIn: parent
      spacing: 7

      Text {
         id: label

         anchors.verticalCenter: parent.verticalCenter
         color: !stud.enabled ? Solarized.base02 : (reach.containsMouse ? Solarized.base1 : Solarized.base0)
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
      }

      Text {
         anchors.verticalCenter: parent.verticalCenter
         visible: stud.hint.length > 0
         text: stud.hint
         color: !stud.enabled ? Solarized.base02 : (reach.containsMouse ? Solarized.base00 : Solarized.base01)
         font.family: Solarized.face
         font.pixelSize: Solarized.size - 1
      }
   }

   MouseArea {
      id: reach

      anchors.fill: parent
      hoverEnabled: true
      onClicked: stud.tapped()
   }
}
