// The stats page, read from a log of its own written on a Wednesday of this year.

import QtQuick
import QtTest
import Timelog

TestCase {
   id: testCase

   name: "Stats"
   width: 1600
   height: 800
   when: windowShown
   // A case is hidden unless it says otherwise, and a page in a hidden case takes no clicks.
   visible: true

   // The page comes before the controller it reads, so it goes first when the two are taken down.
   Component {
      id: pageMaker

      Item {
         property alias stats: stats

         width: testCase.width
         height: testCase.height

         StatsView {
            id: stats

            anchors.fill: parent
            sheet: controller.sheet
         }

         Controller {
            id: controller
         }
      }
   }

   // Admin comes to eight hours: six under baz, one under mail, and one under no configured tag.
   // Office comes to three, and nothing is logged under upkeep.
   function page() {
      const day = fixture.shift(fixture.monday(), 2);
      const stamp = time => day + " " + time + " +0000: ";
      fixture.start("[tasks]\nadmin = [\"foo: bar: baz\", \"mail\"]\noffice = [\"cool\"]\nupkeep = [\"food\"]\n",
                    stamp("09:00") + "start\n"
                    + stamp("11:00") + "admin: foo: bar: baz: claims\n"
                    + stamp("12:00") + "admin: mail: answered\n"
                    + stamp("15:00") + "office: cool: tile cache\n"
                    + stamp("16:00") + "admin: a call\n"
                    + stamp("20:00") + "admin: foo: bar: baz: more claims\n",
                    "");
      const holder = createTemporaryObject(pageMaker, testCase);
      verify(holder !== null);
      return holder.stats;
   }

   // A click, and the frame after it, by which time the rows stand where they are drawn.
   function click(stats, item) {
      mouseClick(item);
      waitForRendering(stats);
   }

   // Every item drawn inside the item whose object name opens with the prefix, however deep, in
   // the order they stand down the page.
   function drawn(item, prefix) {
      const found = [];
      const walk = function (at) {
         for (let child = 0; child < at.children.length; child++) {
            const one = at.children[child];
            if (one.objectName.startsWith(prefix) && one.visible)
               found.push(one);
            walk(one);
         }
      };
      walk(item);
      return found.sort((one, other) => one.mapToItem(null, 0, 0).y - other.mapToItem(null, 0, 0).y);
   }

   // The keys of the rows drawn, in the order they stand.
   function keysOf(stats) {
      return drawn(stats, "name:").map(area => area.objectName.substring("name:".length));
   }

   // What the drawn totals say, in the order the rows stand.
   function totalsOf(stats) {
      return drawn(stats, "total:").map(total => total.text);
   }

   function opener(stats, key) {
      const found = findChild(stats, "opener:" + key);
      verify(found !== null);
      return found;
   }

   function test_eachRowEndsInItsTotal() {
      const stats = page();
      compare(keysOf(stats), ["admin", "office", "upkeep"]);
      compare(totalsOf(stats), ["8", "3", "-"]);
   }

   function test_onlyACategoryWithSomethingLoggedOffersAPlus() {
      const stats = page();
      compare(opener(stats, "admin").visible, true);
      compare(opener(stats, "admin").text, "+");
      compare(opener(stats, "office").visible, true);
      compare(opener(stats, "upkeep").visible, false);
   }

   function test_thePlusOpensTheLastPiecesOfTheTagsUnderTheCategory() {
      const stats = page();
      click(stats, opener(stats, "admin"));

      // The largest part first, and equal ones in alphabetical order. An entry no configured tag
      // covers stands under the name of its category. The category leaves its own total out.
      compare(keysOf(stats), ["admin", "admin: baz", "admin: admin", "admin: mail", "office", "upkeep"]);
      compare(totalsOf(stats), ["", "6", "1", "1", "3", "-"]);
      compare(opener(stats, "admin").text, "-");

      // A part counts only its own hours in the week it was logged in.
      const baz = stats.sheet.partsOf("admin")[0];
      compare(baz.name, "baz");
      compare(baz.cells.filter(cell => cell.text !== "" && cell.text !== "-").map(cell => cell.text), ["6"]);
   }

   function test_aSecondClickClosesTheCategoryAndBringsItsTotalBack() {
      const stats = page();
      click(stats, opener(stats, "admin"));
      click(stats, opener(stats, "admin"));
      compare(keysOf(stats), ["admin", "office", "upkeep"]);
      compare(totalsOf(stats), ["8", "3", "-"]);
      compare(opener(stats, "admin").text, "+");
   }

   function test_twoCategoriesOpenAtOnce() {
      const stats = page();
      click(stats, opener(stats, "admin"));
      click(stats, opener(stats, "office"));
      compare(keysOf(stats), ["admin", "admin: baz", "admin: admin", "admin: mail", "office", "office: cool", "upkeep"]);
      compare(totalsOf(stats), ["", "6", "1", "1", "", "3", "-"]);
   }

   function test_aPickedRowStaysPickedWhileACategoryAboveItOpens() {
      const stats = page();
      click(stats, findChild(stats, "name:office"));
      compare(stats.chosen, "office");
      click(stats, opener(stats, "admin"));
      compare(stats.chosen, "office");
      click(stats, findChild(stats, "name:office"));
      compare(stats.chosen, "");
   }
}
