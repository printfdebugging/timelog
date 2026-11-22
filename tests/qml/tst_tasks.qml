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

   function test_theHeadingsStandInAlphabeticalOrder() {
      const pane = paneOver("upkeep: food: buy rice\ngoal: office: cool: ship the sidebar\noffice: cool: write the patch\n");
      compare(headingsOf(pane), ["office", "upkeep"]);
   }
}
