// The candidates for a completion, with the one that would be taken marked.
//
// It holds a few rows and scrolls past that, so it never covers the page it is over. Both the
// entry field on the day page and the panel that edits the plan put their choices in one of
// these, so the two read and answer the same way.

import QtQuick
import QtQuick.Controls

Popup {
   id: choices

   property var names: []
   readonly property int most: 6

   signal taken(string said)

   width: 260
   height: Math.min(choices.most, list.count) * 22 + 10
   padding: 4
   closePolicy: Popup.NoAutoClose

   // A list of one is not a choice, so it is held back where whoever asked says what it is on its
   // own, which is what held means. The list opens for everything else, the one match that cannot
   // be shown any other way included.
   function begin(said, held) {
      choices.names = said;
      list.currentIndex = said.length > 0 ? 0 : -1;
      if (said.length > 1 || (said.length === 1 && !held))
         choices.open();
      else
         choices.close();
   }

   // Nothing is on offer any more, whether the list was up or the one was held back.
   function dismiss() {
      choices.names = [];
      list.currentIndex = -1;
      choices.close();
   }

   // The one thing on offer, whether or not the list is open.
   function only() {
      return choices.names.length > 0 ? choices.names[0] : "";
   }

   function step(by) {
      if (list.count === 0)
         return;
      list.currentIndex = Math.max(0, Math.min(list.count - 1, list.currentIndex + by));
      list.positionViewAtIndex(list.currentIndex, ListView.Contain);
   }

   function take() {
      if (!choices.opened || list.currentIndex < 0)
         return;
      const said = choices.names[list.currentIndex];
      choices.close();
      choices.taken(said);
   }

   // The one that would be taken, for whatever wants to say so somewhere else.
   function marked() {
      if (list.currentIndex < 0 || list.currentIndex >= choices.names.length)
         return "";
      return choices.names[list.currentIndex];
   }

   background: Rectangle {
      color: Solarized.base02
      border.width: 1
      border.color: Solarized.base01
   }

   ListView {
      id: list

      anchors.fill: parent
      clip: true
      model: choices.names
      boundsBehavior: Flickable.StopAtBounds

      delegate: Item {
         id: row

         required property int index
         required property string modelData

         width: list.width
         height: 22

         Rectangle {
            anchors.fill: parent
            color: Solarized.base01
            visible: list.currentIndex === row.index
         }

         Text {
            anchors.left: parent.left
            anchors.leftMargin: 6
            anchors.right: parent.right
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: row.modelData
            color: list.currentIndex === row.index ? Solarized.base03 : Solarized.base0
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
         }

         MouseArea {
            anchors.fill: parent
            onClicked: {
               list.currentIndex = row.index;
               choices.take();
            }
         }
      }
   }
}
