// A folder that is a git clone, kept in step with its upstream or left alone, as the box under the
// folder in the panel that asks where the log is says.

import QtQuick
import QtTest
import Timelog

TestCase {
   id: testCase

   name: "Sync"
   width: 1000
   height: 800
   when: windowShown
   // A case is hidden unless it says otherwise, and a page in a hidden case takes no clicks.
   visible: true

   Component {
      id: controllerMaker

      Controller {}
   }

   // The panel comes before the controller it reads, so it goes first when the two are taken
   // down.
   Component {
      id: panelMaker

      Item {
         property alias panel: panel
         property alias controller: controller

         width: testCase.width
         height: testCase.height

         SourcePanel {
            id: panel

            width: 620
            controller: controller
         }

         Controller {
            id: controller
         }
      }
   }

   // A bare upstream holding a log of one line, and a clone of it, whose path comes back.
   function cloneOfALog() {
      const first = fixture.start("[tasks]\noffice = [\"cool\"]\n", "2026-11-09 09:00 +0000: arrived\n", "");
      fixture.git(first, ["init", "-q", "-b", "main"]);
      fixture.git(first, ["add", "."]);
      fixture.git(first, ["commit", "-q", "-m", "a log"]);
      fixture.git(first, ["clone", "-q", "--bare", first, first + ".git"]);
      fixture.git(first, ["clone", "-q", first + ".git", first + "-clone"]);
      return first + "-clone";
   }

   function upstreamLog(clone) {
      return fixture.git(clone, ["show", "origin/main:log.txt"]);
   }

   function test_aCloneIsKeptInStepWhileAutoSyncIsOn() {
      const clone = cloneOfALog();
      const controller = createTemporaryObject(controllerMaker, testCase);
      compare(controller.useDirectory(clone, true), "");
      verify(controller.autoSync);

      verify(controller.addEntry("office: cool: tile cache"));
      tryVerify(() => {
         fixture.git(clone, ["fetch", "-q"]);
         return upstreamLog(clone).indexOf("office: cool: tile cache") >= 0;
      }, 10000);
      // The round that pushed has finished, so no git is running when the case ends.
      tryVerify(() => controller.reachable, 10000);
   }

   function test_aCloneIsLeftAloneWhileAutoSyncIsOff() {
      const clone = cloneOfALog();
      const controller = createTemporaryObject(controllerMaker, testCase);
      compare(controller.useDirectory(clone, false), "");
      verify(!controller.autoSync);

      verify(controller.addEntry("office: cool: tile cache"));
      verify(fixture.read(clone + "/log.txt").indexOf("office: cool: tile cache") >= 0);

      // Long enough for a round of keeping in step to have committed and pushed, had one run.
      wait(1500);
      compare(fixture.git(clone, ["status", "--porcelain"]).trim(), "M log.txt");
      compare(fixture.git(clone, ["rev-list", "--count", "HEAD"]).trim(), "1");
      verify(upstreamLog(clone).indexOf("office: cool: tile cache") < 0);
      // Nothing set the checkout up for syncing either.
      const attributes = clone + "/" + fixture.git(clone, ["rev-parse", "--git-path", "info/attributes"]).trim();
      verify(fixture.read(attributes).indexOf("merge=union") < 0);
   }

   function test_theBoxIsKeptWithTheFolderAndShownAgain() {
      const clone = cloneOfALog();
      const holder = createTemporaryObject(panelMaker, testCase);
      const controller = holder.controller;
      const panel = holder.panel;
      panel.ask();
      const box = findChild(panel, "autoSync");
      verify(box.checked);

      panel.directory.text = clone;
      mouseClick(box);
      verify(!box.checked);
      panel.useDirectory();
      compare(panel.trouble, "");
      verify(!controller.autoSync);
      verify(fixture.read(fixture.sourcePath()).indexOf("sync = false") >= 0);

      // The panel opened again shows the setting as it was kept.
      mouseClick(box);
      verify(box.checked);
      panel.ask();
      verify(!box.checked);
   }
}
