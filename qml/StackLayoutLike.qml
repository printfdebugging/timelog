// One child visible at a time, chosen by number. Qt Quick Layouts is not pulled in for this.

import QtQuick

Item {
   id: stack

   default property alias content: holder.data
   property int shown: 0

   Item {
      id: holder

      anchors.fill: parent
   }

   onShownChanged: apply()
   Component.onCompleted: apply()

   function apply() {
      for (let at = 0; at < holder.children.length; ++at) {
         const child = holder.children[at];
         child.anchors.fill = holder;
         child.visible = at === shown;
      }
   }
}
