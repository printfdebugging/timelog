// Where the time of a period went. The nesting is the chain of an entry rather than anything the
// configuration says, so work nobody listed still shows.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property BreakdownModel where: page.controller.where

   // Everything the page can do, named once. The keys below and the buttons further down both
   // come here, so a key and the button printed with it can never come apart.
   function activate(what) {
      switch (what) {
      case "day":
         page.where.span = 0;
         return true;
      case "week":
         page.where.span = 1;
         return true;
      case "month":
         page.where.span = 2;
         return true;
      case "year":
         page.where.span = 3;
         return true;
      case "prev":
         page.step(-1);
         return true;
      case "next":
         page.step(1);
         return true;
      case "today":
         page.controller.goToday();
         return true;
      case "reload":
         page.controller.reload();
         return true;
      }
      return false;
   }

   function pressed(key, modifiers) {
      if (modifiers & Qt.ControlModifier)
         return false;
      switch (key) {
      case Qt.Key_D:
         return page.activate("day");
      case Qt.Key_W:
         return page.activate("week");
      case Qt.Key_M:
         return page.activate("month");
      case Qt.Key_Y:
         return page.activate("year");
      case Qt.Key_P:
         return page.activate("prev");
      case Qt.Key_N:
         return page.activate("next");
      case Qt.Key_T:
         return page.activate("today");
      case Qt.Key_R:
         return page.activate("reload");
      }
      return false;
   }

   function step(by) {
      const when = page.where.dateAfter(by);
      if (when.length > 0)
         page.controller.date = when;
   }

   Column {
      anchors.fill: parent
      spacing: 0

      // ------------------------------------------------------------------ the controls

      Item {
         width: parent.width
         height: 38

         Pills {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            names: ["day", "week", "month", "year"]
            keys: ["d", "w", "m", "y"]
            shown: page.where.span
            onPicked: function (at) {
               page.activate(["day", "week", "month", "year"][at]);
            }
         }

         Row {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            Stud {
               text: "prev"
               key: "p"
               onTapped: page.activate("prev")
            }

            Stud {
               text: "next"
               key: "n"
               onTapped: page.activate("next")
            }

            Stud {
               text: "today"
               key: "t"
               onTapped: page.activate("today")
            }

            Stud {
               text: "reload"
               key: "r"
               onTapped: page.activate("reload")
            }
         }
      }

      // ------------------------------------------------------------------ what it is

      Item {
         width: parent.width
         height: 32

         Text {
            id: heading

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "WHERE THE TIME WENT"
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Text {
            anchors.left: heading.right
            anchors.leftMargin: 18
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: page.where.periodText + "   " + (page.where.dayCount === 1 ? "1 day" : page.where.dayCount + " days to " + page.where.lastText) + "   " + page.where.totalText + " logged"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
         }
      }

      // ------------------------------------------------------------------ the breakdown

      ListView {
         width: parent.width
         height: page.height - 38 - 32 - tail.height
         clip: true
         model: page.where
         boundsBehavior: Flickable.StopAtBounds
         ScrollBar.vertical: ScrollBar {}

         delegate: Item {
            id: line

            required property bool isGroup
            required property string name
            required property string spent
            required property real bar
            required property string shareText

            width: ListView.view.width
            height: line.isGroup ? 24 : 21

            Text {
               id: label

               x: line.isGroup ? 12 : 30
               anchors.verticalCenter: parent.verticalCenter
               width: (line.isGroup ? 150 : 132)
               elide: Text.ElideRight
               text: line.name
               color: line.isGroup ? Solarized.base1 : Solarized.base00
               font.family: Solarized.face
               font.pixelSize: Solarized.size - (line.isGroup ? 0 : 1)
               font.bold: line.isGroup
            }

            Text {
               id: numbers

               anchors.right: parent.right
               anchors.rightMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               width: 104
               horizontalAlignment: Text.AlignRight
               text: line.spent + "  " + line.shareText
               color: line.isGroup ? Solarized.base0 : Solarized.base01
               font.family: Solarized.face
               font.pixelSize: Solarized.size - (line.isGroup ? 0 : 1)
            }

            Meter {
               anchors.verticalCenter: parent.verticalCenter
               x: 162
               width: Math.max(0, numbers.x - x - 12)
               share: line.bar
               lit: line.isGroup ? Solarized.base0 : Solarized.base01
               full: line.isGroup ? Solarized.base0 : Solarized.base01
            }
         }
      }

      // ------------------------------------------------------------------ what nothing claimed

      Item {
         id: tail

         width: parent.width
         height: 30

         Rectangle {
            width: parent.width
            height: 1
            color: Solarized.base02
         }

         Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: "not logged"
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         Text {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: 104
            horizontalAlignment: Text.AlignRight
            text: page.where.unloggedText + "  " + page.where.unloggedShare
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }
      }
   }
}
