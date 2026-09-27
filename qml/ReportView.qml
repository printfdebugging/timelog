// What would be sent, and the sending of it. The reader checks this before anything leaves the
// machine, so it is the page that has to be right rather than the one that has to be handsome.

import QtQuick
import QtQuick.Controls
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property ReportModel report: page.controller.report

   property bool copied: false

   function copyReport() {
      page.controller.copy(page.controller.reportFor(page.report.category));
      page.copied = true;
      saidCopied.restart();
   }

   Timer {
      id: saidCopied

      interval: 1200
      onTriggered: page.copied = false
   }

   // Everything the page can do, named once. The keys below and the buttons further down both
   // come here, so a key and the button printed with it can never come apart.
   function activate(what) {
      switch (what) {
      case "day":
         page.report.span = 0;
         return true;
      case "week":
         page.report.span = 1;
         return true;
      case "month":
         page.report.span = 2;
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
      case "copy":
         page.copyReport();
         return true;
      case "send":
         page.report.ask();
         return true;
      case "confirm":
         page.report.confirm();
         return true;
      case "stop":
         page.report.cancel();
         return true;
      }
      return false;
   }

   function pressed(key, modifiers) {
      // A question about sending holds the keyboard while it stands, because the one key that
      // answers it must not also be a key that does something else.
      if (page.report.asking) {
         if (key === Qt.Key_Return || key === Qt.Key_Enter)
            return page.activate("confirm");
         if (key === Qt.Key_Escape)
            return page.activate("stop");
         return true;
      }

      if (modifiers & Qt.ControlModifier)
         return key === Qt.Key_C ? page.activate("copy") : false;

      switch (key) {
      case Qt.Key_D:
         return page.activate("day");
      case Qt.Key_W:
         return page.activate("week");
      case Qt.Key_M:
         return page.activate("month");
      case Qt.Key_P:
         return page.activate("prev");
      case Qt.Key_N:
         return page.activate("next");
      case Qt.Key_T:
         return page.activate("today");
      case Qt.Key_R:
         return page.activate("reload");
      case Qt.Key_S:
         return page.activate("send");
      }
      return false;
   }

   function step(by) {
      const when = page.report.dateAfter(by);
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

         Row {
            id: picks

            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            spacing: 16

            Pills {
               names: ["day", "week", "month"]
               keys: ["d", "w", "m"]
               shown: page.report.span
               onPicked: function (at) {
                  page.activate(["day", "week", "month"][at]);
               }
            }

            Pills {
               visible: page.report.categories.length > 1
               names: page.report.categories
               shown: Math.max(0, page.report.categories.indexOf(page.report.category))
               onPicked: function (at) {
                  page.report.category = page.report.categories[at];
               }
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

            // Reading the three files again is the only refreshing this page has: everything else
            // it shows is worked out from them as they are.
            Stud {
               text: "reload"
               key: "r"
               onTapped: page.activate("reload")
            }

            // What is on the page is what goes on the wire, so the copy is that same text rather
            // than a second rendering of it.
            Stud {
               text: page.copied ? "copied" : "copy"
               key: "^c"
               enabled: page.report.dayCount > 0
               onTapped: page.activate("copy")
            }

            Stud {
               text: page.report.sending ? "sending" : "send"
               key: "s"
               enabled: page.report.anythingToSend && !page.report.asking
               onTapped: page.activate("send")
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
            text: "REPORT"
            color: Solarized.base1
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
            font.bold: true
         }

         Text {
            anchors.left: heading.right
            anchors.leftMargin: 18
            anchors.right: where.left
            anchors.rightMargin: 16
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: page.report.periodText + "   " + page.report.category + "   " + (page.report.dayCount === 1 ? "1 day" : page.report.dayCount + " days") + "   " + page.report.totalText
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 1
         }

         Text {
            id: where

            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(implicitWidth, page.width * 0.42)
            horizontalAlignment: Text.AlignRight
            elide: Text.ElideMiddle
            text: page.report.address.length > 0 ? page.report.address : "nowhere to send it"
            color: page.report.address.length > 0 ? Solarized.base01 : Solarized.yellow
            font.family: Solarized.face
            font.pixelSize: Solarized.size - 2
         }
      }

      // ------------------------------------------------------------------ the report itself

      Item {
         width: parent.width
         height: page.height - 38 - 32 - foot.height

         Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.top: parent.top
            anchors.topMargin: 6
            visible: page.report.dayCount === 0
            text: page.report.categories.length === 0 ? "the configuration names no server for any category, so there is nothing to report" : "nothing logged under " + page.report.category + " in this " + ["day", "week", "month"][page.report.span]
            color: Solarized.base01
            font.family: Solarized.face
            font.pixelSize: Solarized.size
         }

         ListView {
            anchors.fill: parent
            clip: true
            model: page.report
            boundsBehavior: Flickable.StopAtBounds
            spacing: 10
            ScrollBar.vertical: ScrollBar {}

            delegate: Item {
               id: dayBlock

               required property string date
               required property string day
               required property string body
               required property string spent

               width: ListView.view.width
               height: name.height + lines.height + 6

               Text {
                  id: name

                  x: 12
                  text: dayBlock.day
                  color: Solarized.base1
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
                  font.bold: true
               }

               Text {
                  anchors.right: parent.right
                  anchors.rightMargin: 12
                  y: name.y
                  text: dayBlock.spent
                  color: Solarized.base01
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size - 1
               }

               // The body is shown exactly as the far end is given it, one "H:MM entry" to a line,
               // because reading something other than what will be sent is no check at all.
               Text {
                  id: lines

                  x: 28
                  y: name.height + 4
                  width: parent.width - 40
                  text: dayBlock.body
                  color: Solarized.base0
                  font.family: Solarized.face
                  font.pixelSize: Solarized.size
                  wrapMode: Text.NoWrap
               }
            }
         }
      }

      // ------------------------------------------------------------------ asking, and what came of it

      Column {
         id: foot

         width: parent.width
         spacing: 0

         Rectangle {
            width: parent.width
            height: page.report.asking ? 34 : 0
            visible: page.report.asking
            color: Solarized.base02

            Text {
               anchors.left: parent.left
               anchors.leftMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               text: page.report.askText
               color: Solarized.base1
               font.family: Solarized.face
               font.pixelSize: Solarized.size
               font.bold: true
            }

            Row {
               anchors.right: parent.right
               anchors.rightMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               spacing: 6

               Stud {
                  text: "send it"
                  key: "return"
                  onTapped: page.activate("confirm")
               }

               Stud {
                  text: "stop"
                  key: "esc"
                  onTapped: page.activate("stop")
               }
            }
         }

         Item {
            width: parent.width
            height: 26

            Text {
               anchors.left: parent.left
               anchors.leftMargin: 12
               anchors.verticalCenter: parent.verticalCenter
               // The two buttons beside the question already carry the keys that answer it, so
               // this line goes on saying where the credentials come from.
               text: page.report.outcome.length > 0 ? page.report.outcome : page.report.credentials
               color: {
                  if (page.report.outcome.length > 0)
                     return page.report.outcomeGood ? Solarized.green : Solarized.red;
                  return page.report.credentialsInTheFile ? Solarized.yellow : Solarized.base01;
               }
               font.family: Solarized.face
               font.pixelSize: Solarized.size - 1
            }

         }
      }
   }
}
