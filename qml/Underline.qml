// The ground of a text field: nothing behind the text and one line under it, lit while the field
// holds the keyboard. A field reads as a line of the page to type on rather than as a box.

import QtQuick
import Timelog

Item {
   id: ground

   property bool focused: false

   implicitHeight: Ink.line

   Rectangle {
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      height: 1
      color: ground.focused ? Ink.lit : Ink.edge
   }
}
