// The tasks page, read from a tasks.txt of its own.

import QtQuick
import QtTest
import Timelog

TestCase {
   id: testCase

   name: "Tasks"
   width: 1000
   height: 800
   when: windowShown
   // A case is hidden unless it says otherwise, and a page in a hidden case takes no clicks.
   visible: true

   readonly property string tasks: "goal: office: cool: ship the sidebar\noffice: cool: write the patch\n"
      + "goal: later: office: rework the menus\noffice: sketch it\nupkeep: food: buy rice\n"

   Component {
      id: controllerMaker

      Controller {}
   }

   Component {
      id: paneMaker

      TaskPane {
         width: testCase.width
         height: testCase.height
      }
   }

   // A page over the tasks given, laid out and ready to be read.
   function paneOver(tasks) {
      fixture.start("[tasks]\noffice = [\"cool\"]\nupkeep = [\"food\"]\n", "", tasks);
      const controller = createTemporaryObject(controllerMaker, testCase);
      const pane = createTemporaryObject(paneMaker, testCase, {
         controller: controller,
         planner: controller.planner
      });
      verify(pane !== null);
      return pane;
   }

   // The rows the page laid out, in the order they stand.
   function rowsOf(pane) {
      return JSON.parse(pane.shown);
   }

   function headingsOf(pane) {
      return rowsOf(pane).filter(row => row.kind === "heading").map(row => row.name);
   }

   function wordsOf(pane) {
      return rowsOf(pane).filter(row => row.kind === "task").map(row => row.text);
   }

   // The drawn row at that place in the list, once the list has made it.
   function rowAt(pane, index) {
      const list = findChild(pane, "taskList");
      tryVerify(() => list.itemAtIndex(index) !== null);
      return list.itemAtIndex(index);
   }

   // Every text drawn inside the item, however deep.
   function textsIn(item) {
      let found = [];
      for (let at = 0; at < item.children.length; at++) {
         const child = item.children[at];
         if (child.visible && child.text !== undefined && typeof child.text === "string")
            found.push(child.text);
         found = found.concat(textsIn(child));
      }
      return found;
   }

   function test_theHeadingsStandInAlphabeticalOrder() {
      const pane = paneOver("upkeep: food: buy rice\ngoal: office: cool: ship the sidebar\noffice: cool: write the patch\n");
      compare(headingsOf(pane), ["office", "upkeep"]);
   }

   function test_everyHeadingStartsOpen() {
      const pane = paneOver(testCase.tasks);
      const headings = rowsOf(pane).filter(row => row.kind === "heading");
      compare(headings.map(row => row.folded), [false, false]);
      compare(wordsOf(pane), ["office: cool: ship the sidebar", "office: cool: write the patch", "office: rework the menus", "office: sketch it", "upkeep: food: buy rice"]);
   }

   function test_aClickOnAHeadingFoldsItAndASecondOpensIt() {
      const pane = paneOver(testCase.tasks);

      const office = rowAt(pane, 0);
      mouseClick(office, 60, office.height / 2);
      compare(rowsOf(pane)[0].folded, true);
      compare(wordsOf(pane), ["upkeep: food: buy rice"]);
      verify(textsIn(rowAt(pane, 0)).some(text => text.endsWith("office ...")));

      mouseClick(rowAt(pane, 0), 60, office.height / 2);
      compare(rowsOf(pane)[0].folded, false);
      compare(wordsOf(pane).length, 5);
   }

   function test_aGoalPutOffForLaterStandsWithTheOthersOfItsHeading() {
      const pane = paneOver(testCase.tasks);
      const goals = rowsOf(pane).filter(row => row.goal).map(row => row.text);
      compare(goals, ["office: cool: ship the sidebar", "office: rework the menus"]);
   }

   function test_aGoalOffersNoMoveToAnotherPage() {
      const pane = paneOver(testCase.tasks);
      const at = rowsOf(pane).findIndex(row => row.goal);
      const goal = rowAt(pane, at);
      mouseMove(goal, goal.width / 2, goal.height / 2);
      const texts = textsIn(goal);
      verify(texts.indexOf("rm") >= 0);
      verify(texts.indexOf("later") < 0);
      verify(texts.indexOf("now") < 0);
   }

   function test_fourTasksTickedInARowShareAnEntry() {
      const directory = fixture.start("[tasks]\noffice = [\"cool\"]\n", "2026-11-09 09:00 +0000: arrived\n", "");
      const controller = createTemporaryObject(controllerMaker, testCase);
      for (const words of ["the tile cache", "the sidebar", "a review", "the docs"])
         verify(controller.addTicked("office: cool: " + words));

      const lines = fixture.read(directory + "/log.txt").trim().split("\n");
      compare(lines.length, 2);
      verify(lines[1].endsWith(": office: cool: the tile cache, the sidebar, a review, the docs"));
   }

   function test_aNewTaskOpensTheFoldedHeadingItGoesUnder() {
      const pane = paneOver(testCase.tasks);
      mouseClick(rowAt(pane, 0), 60, rowAt(pane, 0).height / 2);
      compare(rowsOf(pane)[0].folded, true);

      pane.add({ text: "office: cool: review it" }, false);
      compare(rowsOf(pane)[0].folded, false);
      verify(wordsOf(pane).indexOf("office: cool: review it") >= 0);
   }

   function test_aBackspaceLeavesTheFieldShorterOnScreen() {
      const pane = paneOver(testCase.tasks);
      const adder = findChild(pane, "adder");
      adder.forceActiveFocus();
      for (const key of [Qt.Key_U, Qt.Key_P, Qt.Key_K, Qt.Key_E, Qt.Key_E, Qt.Key_P, Qt.Key_Colon, Qt.Key_Space, Qt.Key_F])
         keyClick(key);
      compare(adder.text, "upkeep: f");
      compare(adder.ghost(), "ood");

      // The rest of the tag is no longer shown after the cursor, so what was deleted stays gone.
      keyClick(Qt.Key_Backspace);
      compare(adder.text, "upkeep: ");
      compare(adder.ghost(), "");

      // Typing brings the offer back.
      keyClick(Qt.Key_F);
      compare(adder.ghost(), "ood");
   }

   function test_aTaskOffersTheWholeOfItsTagsAlone() {
      const controller = paneOver(testCase.tasks).controller;

      // A task offers the whole of its tags and none of the shorter chains they open with.
      // "office" is offered because "office: sketch it" is filed under it alone, and "upkeep" is
      // not, since every task under it goes on to "food".
      compare(controller.matchingChains("office"), ["office", "office: cool"]);
      compare(controller.matchingChains("upkeep"), ["upkeep: food"]);
   }

   function test_aTagTakenOnceIsOfferedFirstFromThenOn() {
      const controller = paneOver(testCase.tasks).controller;

      // Taking one from lower down the list puts it at the top the next time, and a new
      // controller still knows it.
      verify(controller.matchingChains("o").indexOf("upkeep: food") > 0);
      controller.rememberChain("upkeep: food");
      compare(controller.matchingChains("o")[0], "upkeep: food");
      const later = createTemporaryObject(controllerMaker, testCase);
      compare(later.matchingChains("o")[0], "upkeep: food");
   }
}
