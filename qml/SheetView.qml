// The log as a timesheet: a panel for each week, closed until it is opened, holding a section for
// each day and a row for each entry of that day.
//
// One cursor walks the whole page, because the rows are one list however they are drawn.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Timelog

Item {
   id: page

   required property Controller controller

   readonly property SheetModel sheet: page.controller.sheet

   property int current: 0

   // The row whose words are open for changing, and -1 while none is.
   property int editing: -1

   // The lines the totals popup is holding, as the name, what it came to and how it stands
   // against the longest of them.
   property var lines: []

   // The page hands the keyboard back to the window when a field is done with it.
   signal keyboard

   function focusTag() {
      bar.take();
   }

   // Everything the page can do, named once, so a key and the control printed with it cannot come
   // apart.
   function activate(what) {
      switch (what) {
      case "write":
         page.focusTag();
         return true;
      case "open":
         page.sheet.toggle(page.current);
         return true;
      case "edit":
         return page.edit(page.current);
      case "totals":
         return page.totals(page.current);
      case "report":
         return page.report(page.current, null);
      case "reload":
         page.controller.reload();
         return true;
      }
      return false;
   }

   function pressed(key, modifiers) {
      switch (key) {
      case Qt.Key_A:
         return page.activate("write");
      case Qt.Key_E:
         return page.activate("edit");
      case Qt.Key_S:
         return page.activate("report");
      case Qt.Key_T:
         return page.activate("totals");
      case Qt.Key_J:
      case Qt.Key_Down:
         page.step(1);
         return true;
      case Qt.Key_K:
      case Qt.Key_Up:
         page.step(-1);
         return true;
      case Qt.Key_G:
         if (modifiers & Qt.ShiftModifier)
            page.toBottom();
         else
            page.toTop();
         return true;
      case Qt.Key_Space:
      case Qt.Key_Return:
      case Qt.Key_Enter:
         return page.activate("open");
      case Qt.Key_R:
         return page.activate("reload");
      }
      return false;
   }

   // Only the words of an entry can be changed. The tag, the day and the hour are what the log
   // was written with, and nothing here rewrites them.
   function edit(at) {
      if (page.sheet.lineOf(at) === 0)
         return false;
      page.current = at;
      page.editing = at;
      return true;
   }

   // Opens the totals popup with its left edge at x and its top at below, or with its bottom at
   // above where there is no room below.
   function hang(said, x, below, above) {
      page.lines = said;

      // The height is worked out from the lines rather than read off the popup, because what the
      // popup is going to measure has not been laid out at the moment it has to be placed.
      sums.height = said.length * (sums.lineHeight + 2) - 2 + 2 * sums.padding;
      sums.x = Math.max(8, x);
      sums.y = below + sums.height > page.height ? Math.max(8, above - sums.height) : below;
      sums.open();
   }

   // What the day or the week went on, hanging off the mark at the end of its row so that it reads
   // as belonging to the row rather than to the window.
   function totals(at) {
      const said = page.sheet.totalsOf(at);
      if (said.length === 0)
         return false;

      page.current = at;

      const row = rows.itemAtIndex(at);
      const spot = row === null ? Qt.point(page.width - 16, 80) : page.mapFromItem(row, row.width - row.markInset, row.height);
      page.hang(said, spot.x - sums.width, spot.y + 4, spot.y - (row === null ? 58 : row.height) - 4);

      return true;
   }

   // What the whole log went on, hanging off the mark beside the heading of the window.
   function totalsOfLog(mark) {
      const said = page.sheet.totalsOfLog();
      if (said.length === 0)
         return false;

      const spot = page.mapFromItem(mark, 0, mark.height);
      page.hang(said, spot.x, spot.y + 4, spot.y + 4);

      return true;
   }

   // What would be sent for the stretch the row covers: the week for a week, the day for a day
   // and for an entry logged on it. It answers false where the configuration marks no server, so
   // nothing at all happens on a machine that submits nowhere.
   //
   // Where it comes from is what says where the menu stands: a right click puts it under the
   // pointer, and the key puts it against the row the cursor is on.
   function report(at, where) {
      if (!page.controller.submission.begin(page.sheet.firstOf(at), page.sheet.lastOf(at)))
         return false;
      page.current = at;

      if (where !== null) {
         menu.popup(where);
         return true;
      }

      // Asked for by the key rather than by the pointer, so it stands against the row the cursor
      // is on rather than wherever the pointer was left.
      const row = rows.itemAtIndex(at);
      menu.popup(row === null ? Qt.point(40, 40) : page.mapFromItem(row, 40, row.height - 6));
      return true;
   }

   // A row lights under the pointer only while the pointer is the thing that is moving. Walking
   // the sheet with the keyboard scrolls rows under a hand that is nowhere near the mouse, and a
   // row lighting up there says the pointer is somewhere it is not.
   property bool pointing: false
   property real wasX: -1
   property real wasY: -1

   // The handler reports a change whenever the row under the pointer changes, which happens when
   // the sheet scrolls under a pointer that has not moved. Only a pointer at a new place on the
   // window counts as one that is moving.
   HoverHandler {
      id: pointer

      onPointChanged: {
         const at = pointer.point.scenePosition;
         if (at.x === page.wasX && at.y === page.wasY)
            return;
         page.wasX = at.x;
         page.wasY = at.y;
         page.pointing = true;
      }
   }

   function step(by) {
      page.pointing = false;
      page.current = Math.max(0, Math.min(rows.count - 1, page.current + by));
      rows.positionViewAtIndex(page.current, ListView.Contain);
   }

   function toTop() {
      page.current = 0;
      rows.positionViewAtBeginning();
   }

   function toBottom() {
      page.current = Math.max(0, rows.count - 1);
      rows.positionViewAtEnd();
   }

   EntryBar {
      id: bar

      anchors.top: parent.top
      anchors.left: parent.left
      anchors.right: parent.right
      controller: page.controller

      onSaved: page.keyboard()
      onDismissed: page.keyboard()
   }

   // The list stands in a scope of its own. A view hands the keyboard to the row it calls current
   // whenever its model is built again, and a key that climbs out of the scope finds the window
   // still listening.
   FocusScope {
      anchors.top: bar.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom

      ListView {
         id: rows

         anchors.fill: parent
         anchors.leftMargin: 24
         anchors.rightMargin: 24
         anchors.topMargin: 16
         anchors.bottomMargin: 16
         clip: true
         spacing: 0
         model: page.sheet
         boundsBehavior: Flickable.StopAtBounds
         ScrollBar.vertical: ScrollBar {}

         // The page keeps its own cursor, so the view has none of its own.
         currentIndex: -1
         keyNavigationEnabled: false
         onCountChanged: rows.currentIndex = -1

         delegate: ItemDelegate {
            id: row

            required property int index
            required property int kind
            required property string title
            required property string tag
            required property string spent
            required property bool open
            required property bool last
            required property int line

            required property bool divides
            readonly property bool isWeek: row.kind === 0
            readonly property bool isDay: row.kind === 1
            readonly property bool isEntry: row.kind === 2
            readonly property bool changing: page.editing === row.index
            readonly property bool marked: page.current === row.index

            width: rows.width
            // An entry is as tall as its words need, so a long one wraps rather than being cut. The
            // row that closes a panel carries the eight pixels its rounded end is inset by, so what
            // stands on it has the same room as any other row.
            readonly property int closing: row.last && !row.isWeek ? 8 : 0
            // A day's box is inset 20 pixels, so its mark sits halfway between the figure and the
            // edge of that box rather than in the column the week's mark takes.
            readonly property int markInset: row.isDay ? 28 : 16

            height: (row.isWeek ? 58 : (row.isDay ? 42 : Math.max(38, said.implicitHeight + 16))) + row.closing
            padding: 0
            hoverEnabled: true

            onClicked: {
               page.current = row.index;
               if (row.isWeek)
                  page.activate("open");
            }

            onDoubleClicked: {
               if (row.isEntry)
                  page.edit(row.index);
            }

            // The right button asks what would be sent for the days this row covers. It accepts
            // only that button, so the left one still reaches the row and the marks on it.
            MouseArea {
               anchors.fill: parent
               acceptedButtons: Qt.RightButton
               onClicked: function (mouse) {
                  page.report(row.index, page.mapFromItem(row, mouse.x, mouse.y));
               }
            }

            onChangingChanged: {
               if (!row.changing)
                  return;
               words.text = row.title;
               words.forceActiveFocus();
               words.selectAll();
            }

            // A week is a panel standing off the page, and everything under it stands on that
            // panel. The corners are rounded at the two ends of a panel and square where one row
            // runs into the next.
            background: Item {
               // The panel a day's own box stands on, which has to be drawn behind it now that the
               // box no longer covers the width of the row.
               Rectangle {
                  anchors.fill: parent
                  visible: row.isDay
                  color: Ink.panel
               }

               // A day is a box of its own standing on the panel, inset the way the line between two
               // entries is, rather than a band running the whole width of it.
               Rectangle {
                  anchors.fill: parent
                  anchors.bottomMargin: row.last ? 8 : 0
                  anchors.leftMargin: row.isDay ? 20 : 0
                  anchors.rightMargin: row.isDay ? 20 : 0
                  radius: row.isDay ? 0 : 8
                  color: {
                     if (row.isWeek)
                        return (row.hovered && page.pointing) || row.marked ? Ink.raised : Ink.panel;
                     if (row.isDay)
                        return Ink.strip;
                     return (row.hovered && page.pointing) || row.marked ? Ink.raised : Ink.panel;
                  }
               }

               // The rounding belongs to the ends of the panel, so the inside corners are covered
               // back up rather than drawn round.
               Rectangle {
                  anchors.left: parent.left
                  anchors.right: parent.right
                  anchors.top: parent.top
                  height: 8
                  visible: !row.isWeek && !row.isDay
                  color: (row.hovered && page.pointing) || row.marked ? Ink.raised : Ink.panel
               }

               Rectangle {
                  anchors.left: parent.left
                  anchors.right: parent.right
                  anchors.bottom: parent.bottom
                  anchors.bottomMargin: row.last ? 8 : 0
                  height: 8
                  visible: !row.last && !row.isDay
                  color: row.isWeek || !row.isDay
                     ? ((row.hovered && page.pointing) || row.marked ? Ink.raised : Ink.panel)
                     : Ink.strip
               }

               // The line between two entries of a day, which is what keeps a run of them
               // readable without a box around each.
               Rectangle {
                  anchors.left: parent.left
                  anchors.right: parent.right
                  anchors.bottom: parent.bottom
                  anchors.leftMargin: 20
                  anchors.rightMargin: 20
                  height: 1
                  visible: (row.isEntry && row.divides) || row.isDay
                  color: Ink.edge
               }

               // The cursor, which is what the keyboard is standing on.
               Rectangle {
                  anchors.left: parent.left
                  anchors.top: parent.top
                  anchors.bottom: parent.bottom
                  anchors.bottomMargin: row.last ? 8 : 0
                  width: 3
                  visible: row.marked
                  color: Ink.lit
               }
            }

            contentItem: Item {

               // A week opens and closes by the mark at its left, which says which way it is now.
               Chevron {
                  id: chevron

                  visible: row.isWeek
                  x: 20
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: -3
                  open: row.open
                  colour: (row.hovered && page.pointing) || row.marked ? Ink.text : Ink.faint
               }

               // A week names itself in the middle of its own panel, which is where a heading
               // belongs when the row is a heading and nothing else.
               Label {
                  id: title

                  visible: row.isWeek
                  anchors.centerIn: parent
                  anchors.verticalCenterOffset: -3
                  text: row.title
                  color: Ink.bright
                  font.family: Ink.face
                  font.pixelSize: Ink.size + 3
                  font.weight: Font.DemiBold
               }

               Label {
                  id: name

                  visible: row.isDay
                  x: 34
                  anchors.verticalCenter: parent.verticalCenter
                  text: row.title
                  color: Ink.text
                  font.family: Ink.face
                  font.pixelSize: Ink.small
                  font.weight: Font.DemiBold
               }

               // What the entry was filed under, and then what was done. The tag stands in a
               // column of its own, so a run of descriptions reads down the page as one column
               // however long the tags beside them are.
               SquareText {
                  id: again

                  visible: row.isEntry && !row.changing
                  x: 20
                  size: 15
                  thickness: 1.25
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: -row.closing / 2
                  colour: repeat.containsMouse ? Ink.lit : Ink.edge

                  MouseArea {
                     id: repeat

                     anchors.fill: parent
                     anchors.margins: -4
                     hoverEnabled: true
                     cursorShape: Qt.PointingHandCursor
                     onClicked: page.controller.addEntry(row.tag.length > 0 ? row.tag + ": " + row.title : row.title)
                  }
               }

               Label {
                  id: filed

                  visible: row.isEntry && !row.changing
                  x: 44
                  width: 200
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: -row.closing / 2
                  elide: Text.ElideRight
                  text: row.tag
                  color: Ink.faint
                  font.family: Ink.face
                  font.pixelSize: Ink.small
               }

               Label {
                  id: said

                  visible: row.isEntry && !row.changing
                  x: filed.x + filed.width + 16
                  width: Math.max(0, number.x - x - 16)
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: -row.closing / 2
                  wrapMode: Text.WordWrap
                  text: row.title
                  color: Ink.text
                  font.family: Ink.face
                  font.pixelSize: Ink.size
               }

               TextField {
                  id: words

                  visible: row.changing
                  x: 28
                  width: Math.max(0, number.x - x - 16)
                  anchors.verticalCenter: parent.verticalCenter
                  maximumLength: 255
                  font.family: Ink.face
                  font.pixelSize: Ink.size

                  Keys.onPressed: function (event) {
                     if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                        // Writing the line builds the model again, which takes this row and
                        // everything standing on it away, so the page is put back in order and
                        // the line and the words are taken in hand before the write rather than
                        // after it.
                        const line = row.line;
                        const said = words.text;
                        page.editing = -1;
                        page.keyboard();
                        page.controller.editDescription(line, said);
                        event.accepted = true;
                     } else if (event.key === Qt.Key_Escape) {
                        page.editing = -1;
                        page.keyboard();
                        event.accepted = true;
                     }
                  }
               }

               // Every figure on the page ends on the same column, so a week, a day and an entry
               // can be read down as one column of times.
               Row {
                  id: number

                  anchors.right: parent.right
                  anchors.rightMargin: 52
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: row.isWeek ? -3 : -row.closing / 2
                  spacing: 8

                  Label {
                     anchors.baseline: total.baseline
                     visible: !row.isEntry
                     text: row.isWeek ? "Total time logged in:" : "Total:"
                     color: Ink.faint
                     font.family: Ink.face
                     font.pixelSize: Ink.small
                  }

                  Label {
                     id: total

                     text: row.spent
                     color: row.isEntry ? Ink.text : Ink.bright
                     font.family: Ink.figures
                     font.pixelSize: Ink.size
                     font.weight: row.isEntry ? Font.Normal : Font.DemiBold
                  }
               }

               // What the week or the day went on, at the end of the row that says what it came
               // to. It is drawn the way the mark that writes an entry again is: there all the time
               // in the dimmest of the greys, and lit under the pointer.
               Info {
                  id: sum

                  visible: row.isWeek || row.isDay
                  anchors.right: parent.right
                  anchors.rightMargin: row.markInset
                  anchors.verticalCenter: parent.verticalCenter
                  anchors.verticalCenterOffset: number.anchors.verticalCenterOffset
                  size: 17
                  thickness: 1.25
                  colour: asked.containsMouse ? Ink.lit : Ink.edge

                  MouseArea {
                     id: asked

                     anchors.fill: parent
                     anchors.margins: -5
                     hoverEnabled: true
                     cursorShape: Qt.PointingHandCursor
                     onClicked: page.totals(row.index)
                  }
               }

               // The pencil comes up under the pointer, and stays out of the way of reading when
               // the pointer is somewhere else. It holds its place either way, so nothing on the
               // row moves as the pointer crosses it.
               Item {
                  anchors.right: parent.right
                  anchors.rightMargin: 16
                  anchors.verticalCenter: parent.verticalCenter
                  width: 24
                  height: 24
                  visible: row.isEntry
                  opacity: (row.hovered && page.pointing) || row.marked ? 1 : 0

                  Behavior on opacity {
                     NumberAnimation {
                        duration: 90
                     }
                  }

                  Canvas {
                     id: nib

                     anchors.fill: parent
                     onPaint: {
                        const one = nib.getContext("2d");
                        one.reset();
                        one.strokeStyle = pencil.containsMouse ? Ink.bright : Ink.faint;
                        one.lineWidth = 1.3;
                        one.lineCap = "round";
                        one.lineJoin = "round";

                        // The body of the pencil, from the tip at the bottom left to the end at
                        // the top right, and the line across it where the wood meets the paint.
                        one.beginPath();
                        one.moveTo(5.5, 18.5);
                        one.lineTo(7.5, 13.5);
                        one.lineTo(16.5, 4.5);
                        one.lineTo(19.5, 7.5);
                        one.lineTo(10.5, 16.5);
                        one.closePath();
                        one.stroke();

                        one.beginPath();
                        one.moveTo(14.5, 6.5);
                        one.lineTo(17.5, 9.5);
                        one.stroke();
                     }
                  }

                  MouseArea {
                     id: pencil

                     anchors.fill: parent
                     hoverEnabled: true
                     onClicked: page.edit(row.index)
                     onContainsMouseChanged: nib.requestPaint()
                  }
               }
            }
         }
      }
   }

   // Where a week went, hanging off the mark that asked for it. It is drawn as the menu is,
   // because it is the same kind of thing: something the row offered, standing over the page
   // until it is dismissed.
   Popup {
      id: sums

      // One line is a name, a bar and a figure, and they are all the same width, so the popup is
      // as wide as a line and as tall as it has lines.
      readonly property int lineWidth: 320
      readonly property int lineHeight: 24

      width: sums.lineWidth + 2 * sums.padding
      padding: 12
      // It holds the keyboard while it stands, so that escape reaches it rather than the page.
      focus: true
      closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside | Popup.CloseOnReleaseOutside

      background: Rectangle {
         radius: 10
         color: Ink.raised
         border.width: 1
         border.color: Ink.edge
      }

      onClosed: page.keyboard()

      contentItem: Column {
         spacing: 2

         Repeater {
            model: page.lines

            delegate: Item {
               id: line

               required property var modelData

               width: sums.lineWidth
               height: sums.lineHeight

               Label {
                  id: name

                  anchors.left: parent.left
                  anchors.verticalCenter: parent.verticalCenter
                  width: 104
                  elide: Text.ElideRight
                  text: line.modelData.name
                  color: Ink.text
                  font.family: Ink.face
                  font.pixelSize: Ink.size
               }

               // The bar is this row against the longest row, since there is nothing else left
               // to measure a week against.
               Rectangle {
                  anchors.left: name.right
                  anchors.leftMargin: 12
                  anchors.verticalCenter: parent.verticalCenter
                  width: Math.max(2, (spent.x - x - 14) * line.modelData.share)
                  height: 6
                  radius: 3
                  color: Ink.lit
               }

               Label {
                  id: spent

                  anchors.right: parent.right
                  anchors.verticalCenter: parent.verticalCenter
                  text: line.modelData.spent
                  color: Ink.bright
                  font.family: Ink.figures
                  font.pixelSize: Ink.size
               }
            }
         }
      }
   }

   // The two things that can be done with a report, and nothing else. The sheet behind it is the
   // preview, so neither of them draws the lines again.
   Menu {
      id: menu

      // Two short rows rather than the tall ones a menu of many items wants, and corners of the
      // roundness the panels on the page are drawn with.
      background: Rectangle {
         implicitWidth: 180
         radius: 6
         color: Ink.raised
         border.width: 1
         border.color: Ink.edge
      }

      // The mark stands in front of the words and takes their colour, so the two dim and light
      // together. Everything else about the row is left to the style.
      component Marked: MenuItem {
         id: item

         property alias mark: held.sourceComponent

         implicitHeight: 30

         // The pointer fills a row. The keyboard, which lands on the first item the moment the
         // menu opens, marks it with a fringe instead, so a menu that has only been opened does
         // not look as though something has already been chosen.
         background: Item {
            Rectangle {
               anchors.fill: parent
               anchors.margins: 3
               radius: 4
               color: item.hovered ? Qt.rgba(1, 1, 1, 0.08) : "transparent"
            }

            Rectangle {
               anchors.left: parent.left
               anchors.leftMargin: 3
               anchors.verticalCenter: parent.verticalCenter
               width: 2
               height: parent.height - 12
               radius: 1
               visible: item.highlighted && !item.hovered
               color: Ink.lit
            }
         }

         contentItem: Row {
            spacing: 10

            Loader {
               id: held

               anchors.verticalCenter: parent.verticalCenter
               width: 15
               height: 15
            }

            Label {
               anchors.verticalCenter: parent.verticalCenter
               text: item.text
               color: item.enabled ? (item.highlighted ? Ink.bright : Ink.text) : Ink.edge
               font: item.font
            }
         }
      }

      Marked {
         id: take

         text: "Copy report"
         mark: ClipboardList {
            size: 15
            thickness: 1.25
            colour: take.enabled ? (take.highlighted ? Ink.bright : Ink.text) : Ink.edge
         }
         onTriggered: page.controller.copy(page.controller.submission.text)
      }

      Marked {
         id: post

         text: "Send report"
         enabled: page.controller.submission.anythingToSend
         mark: CloudUpload {
            size: 15
            thickness: 1.25
            colour: post.enabled ? (post.highlighted ? Ink.bright : Ink.text) : Ink.edge
         }
         onTriggered: page.controller.submission.ask()
      }
   }

   Label {
      anchors.centerIn: parent
      visible: rows.count === 0
      text: page.controller.error.length > 0 ? "" : "nothing logged yet"
      color: Ink.faint
      font.family: Ink.face
      font.pixelSize: Ink.size
   }
}
