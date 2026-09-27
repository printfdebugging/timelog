// A row of pills, one of them pressed. Picking one is a single click anywhere on it.
//
// A pill is square-cornered like the box an entry is typed into, and takes a lighter grey for its
// edge than that box does, so a thing you press reads apart from a thing you fill in. The key that
// works it is printed at the end of the label in a dimmer tone.

import QtQuick

Row {
   id: pills

   property var names: []
   // One key for each name, or nothing at all where the names come from the configuration and no
   // letter can be promised for them.
   property var keys: []
   property int shown: 0

   signal picked(int at)

   spacing: 4

   Repeater {
      model: pills.names

      delegate: Rectangle {
         id: pill

         required property int index
         required property string modelData

         readonly property bool held: pills.shown === pill.index
         readonly property string hint: pill.index < pills.keys.length ? pills.keys[pill.index].toUpperCase() : ""

         // Sized from its own label, so a long name is never cut and a short one is never padded
         // out to match it.
         width: body.implicitWidth + 20
         height: 24
         color: pill.held ? Solarized.base1 : "transparent"
         border.width: 1
         border.color: pill.held ? Solarized.base1 : (reach.containsMouse ? Solarized.base0 : Solarized.base00)
         antialiasing: false

         Row {
            id: body

            anchors.centerIn: parent
            spacing: 7

            Text {
               anchors.verticalCenter: parent.verticalCenter
               text: pill.modelData
               color: pill.held ? Solarized.base03 : (reach.containsMouse ? Solarized.base1 : Solarized.base0)
               font.family: Solarized.face
               font.pixelSize: Solarized.size - 1
            }

            Text {
               anchors.verticalCenter: parent.verticalCenter
               visible: pill.hint.length > 0
               text: pill.hint
               // On a pressed pill the ground is light, so a dimmer tone is one that moves towards
               // the fill rather than away from it.
               color: pill.held ? Solarized.base01 : (reach.containsMouse ? Solarized.base00 : Solarized.base01)
               font.family: Solarized.face
               font.pixelSize: Solarized.size - 1
            }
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
