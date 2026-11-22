// How long the stats page takes to make over ten years of log, the year it shows holding about
// 4300 entries. A measurement to compare before and after a change, and nothing here fails on a
// time.

import QtQuick
import QtTest
import Timelog

TestCase {
   id: testCase

   name: "StatsPage"
   width: 1600
   height: 800
   when: windowShown
   // A case is hidden unless it says otherwise, and a page in a hidden case takes no clicks.
   visible: true

   Controller {
      id: controller
   }

   Component {
      id: pageMaker

      StatsView {
         width: testCase.width
         height: testCase.height
      }
   }

   function initTestCase() {
      const directory = fixture.start(fixture.generatedConfig(), fixture.generatedLog(10), "");
      compare(controller.useDirectory(directory), "");
   }

   function benchmark_makingThePage() {
      const page = pageMaker.createObject(testCase, { sheet: controller.sheet });
      compare(page.table.rows.length, 8);
      page.destroy();
   }
}
