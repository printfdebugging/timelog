// A row of choices with one of them taken, which is a tab bar: picking one is a single click
// anywhere on it, and the key that works it is printed after the name in a dimmer tone.

import QtQuick
import QtQuick.Controls
import Timelog

TabBar {
   id: pills

   property var names: []
   // One key for each name, or nothing at all where the names come from the configuration and no
   // letter can be promised for them.
   property var keys: []
   property int shown: 0

   signal picked(int at)

   currentIndex: pills.shown
   onCurrentIndexChanged: {
      if (pills.currentIndex !== pills.shown)
         pills.picked(pills.currentIndex);
   }

   background: Rectangle {
      color: "transparent"
   }

   Repeater {
      model: pills.names

      delegate: TabButton {
         id: pill

         required property int index
         required property string modelData

         readonly property string hint: pill.index < pills.keys.length ? pills.keys[pill.index].toUpperCase() : ""

         // Sized from its own name, so a long one is never cut and a short one is never padded
         // out to match it.
         width: implicitContentWidth + 32
         height: 32

         contentItem: Row {
            spacing: 8

            Label {
               anchors.verticalCenter: parent.verticalCenter
               text: pill.modelData
               color: pills.shown === pill.index ? Ink.bright : (pill.hovered ? Ink.text : Ink.faint)
               font.family: Ink.face
               font.pixelSize: Ink.size
               font.weight: pills.shown === pill.index ? Font.DemiBold : Font.Normal
            }

            Label {
               anchors.verticalCenter: parent.verticalCenter
               visible: pill.hint.length > 0
               text: pill.hint
               color: pills.shown === pill.index ? Ink.lit : Ink.edge
               font.family: Ink.figures
               font.pixelSize: Ink.small
            }
         }
      }
   }
}
