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
               shown: page.report.span
               onPicked: function (at) {
                  page.report.span = at;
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
               onTapped: page.step(-1)
            }

            Stud {
               text: "next"
               onTapped: page.step(1)
            }

            Stud {
               text: "today"
               onTapped: page.controller.goToday()
            }

            // Reading the three files again is the only refreshing this page has: everything else
            // it shows is worked out from them as they are.
            Stud {
               text: "reload"
               onTapped: page.controller.reload()
            }

            // What is on the page is what goes on the wire, so the copy is that same text rather
            // than a second rendering of it.
            Stud {
               text: page.copied ? "copied" : "copy"
               enabled: page.report.dayCount > 0
               onTapped: page.copyReport()
            }

            Stud {
               text: page.report.sending ? "sending" : "send"
               enabled: page.report.anythingToSend && !page.report.asking
               onTapped: page.report.ask()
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
                  onTapped: page.report.confirm()
               }

               Stud {
                  text: "stop"
                  onTapped: page.report.cancel()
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
               text: {
                  if (page.report.asking)
                     return "return sends it, escape stops";
                  if (page.report.outcome.length > 0)
                     return page.report.outcome;
                  return page.report.credentials;
               }
               color: {
                  if (page.report.asking)
                     return Solarized.base1;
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
