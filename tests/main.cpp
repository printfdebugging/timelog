// The core measured without a display. Every case here reads the fixture log under
// tests/fixtures, or a short log written inline where the case needs a shape the fixture does not
// have.

#include <QtTest>

#include <QDir>
#include <QHostAddress>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>

#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

#include "timelog/civil.hpp"
#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/report.hpp"
#include "timelog/repository.hpp"
#include "timelog/sheet.hpp"
#include "timelog/store.hpp"
#include "timelog/submitter.hpp"
#include "timelog/source.hpp"
#include "timelog/tasks.hpp"

using namespace timelog;

namespace
{

std::string fixture(const char *name)
{
   return std::string(TIMELOG_FIXTURES) + "/" + name;
}

const Config &fixtureConfig()
{
   static Config held = []
   {
      std::string trouble;
      Config one = readConfig(fixture("config.toml"), &trouble);
      if (!trouble.empty()) qWarning("config: %s", trouble.c_str());
      return one;
   }();
   return held;
}

const std::vector<Entry> &fixtureEntries()
{
   static const std::vector<Entry> held = readEntries(fixture("log.txt"));
   return held;
}

// A directory holding a copy of the fixture, so a case that writes does not touch the one under
// version control.
bool layOut(const QTemporaryDir &room)
{
   for (const char *name : { "config.toml", "log.txt" })
   {
      const QString from = QString(TIMELOG_FIXTURES) + "/" + name;
      const QString to = room.filePath(name);
      if (!QFile::copy(from, to)) return false;
   }
   return true;
}

}  // namespace

class TimelogTests : public QObject
{
   Q_OBJECT

   private slots:
   void theFixtureIsReadable();

   void aPrefixMatchesAWholePiece();
   void aPrefixNeverMatchesAcrossAWordBoundary();

   void anEntryThroughMidnightBecomesTwo();
   void anEntryEndingAtMidnightStaysWithTheDayItRanIn();
   void anEntryMarkedWithThreeAsterisksIsLeftOut();
   void anEntryMarkedWithTwoAsterisksIsCountedAndMarked();

   void durationsReadWithAColon();
   void midnightAtTheEndOfADayReadsAsTwentyFour();

   void aChoiceMatchesAnywhereAndTheOpeningOnesComeFirst();
   void aChoiceMatchesTheLettersTypedInOrder();
   void aTagComesBeforeTheChainsUnderIt();

   void anEntryIsFiledUnderTheLongestTagItSitsUnder();
   void aLengthIsWrittenAsHoursAndMinutes();
   void whatAnEntryWouldBeWorthIsTheGapFromTheLastStamp();
   void aWeekBelongsToTheYearItsThursdayFallsIn();
   void theLogReadsAsWeeksAndDaysNewestFirst();
   void aDayAddsUpTheStretchesItsStampsMeasure();
   void aWeekGathersItsMinutesUnderTheFirstPieceOfEachChain();
   void aDayGathersOnlyItsOwnMinutes();
   void eachTagIsCountedWeekByWeek();
   void aCategoryIsSplitByTheLastPieceOfItsTags();

   void aServerIsNamedForACategory();
   void aServerIsMarkedForSubmitting();
   void aValueOpeningWithADollarIsReadFromTheEnvironment();

   void theReportStripsTheCategoryAndSortsLongestFirst();
   void aReportGoesOnTheWireAsAFieldADay();
   void aPeriodWithNothingInItSendsNothing();
   void wordsLongerThanALineAreCutShortOnlyInTheReport();

   void aReportGoesOverTheWireAsOneForm();
   void aFarEndThatRefusesIsNeverCalledSent();
   void anAddressNothingAnswersOnComesBackAsAnError();
   void aTargetWithNoAddressNeverOpensAConnection();

   void writingAnEntryPutsItOnTheEndOfTheLog();
   void editingAnEntryLeavesItsStampAlone();
   void removingAnEntryGivesItsTimeToTheOneAfterIt();
   void tasksTickedTogetherShareAnEntry();
   void aTaskTickedApartOrUnderAnotherCategoryHasALineOfItsOwn();

   void tasksStandUnderTheirCategoryInAlphabeticalOrder();
   void theLastColonAndSpaceSeparateTheTagsFromTheTask();
   void aNewTaskJoinsTheOthersOfItsCategory();
   void tickingAndRewordingATaskChangesOnlyItsLine();
   void aNewTaskGoesToTheEndOfTheFirstOpenGoal();
   void aTaskMovesUnderAnotherGoalOfItsCategory();
   void aGoalMovesWithItsTasks();
   void aGoalPutOffForLaterKeepsItsTasks();
   void aDoneLineKeepsTheTimeItWasClosed();
   void aLineKeepsTheTimeItWasWritten();
   void theSourceChosenOnceIsReadBackNextTime();
   void aFolderIsSyncedUnlessTheSourceSaysNot();

   void aLineWrittenOnOneMachineReachesTheOther();
   void linesAddedOnTwoMachinesAtOnceAreBothKept();
   void aMachineWithoutGitSaysSo();
   void aFolderClosedDuringARoundLetsTheRoundEnd();
};

void TimelogTests::theFixtureIsReadable()
{
   QVERIFY(!fixtureEntries().empty());
}

void TimelogTests::aPrefixMatchesAWholePiece()
{
   QVERIFY(matches("office", "office"));
   QVERIFY(matches("office: cool", "office"));
   QVERIFY(matches("office: cool: fixed the tile cache", "office"));
   QVERIFY(matches("office: cool: fixed the tile cache", "office: cool"));
}

void TimelogTests::aPrefixNeverMatchesAcrossAWordBoundary()
{
   QVERIFY(!matches("officework", "office"));
   QVERIFY(!matches("officework: a name that only looks like office", "office"));
   QVERIFY(!matches("office:cool", "office"));
   QVERIFY(!matches("off", "office"));
   QVERIFY(!matchesAny("officework: a name that only looks like office", { "office", "sleep" }));
}

void TimelogTests::anEntryThroughMidnightBecomesTwo()
{
   const std::vector<Entry> entries = parseEntries(
       "2026-09-24 23:10 +0530: editor: roots: text shaping\n"
       "2026-09-25 07:30 +0530: sleep\n"
   );

   QCOMPARE(static_cast<int>(entries.size()), 2);

   // The evening part belongs to the day it began on and runs to midnight.
   QCOMPARE(entries[0].date, std::string("2026-09-24"));
   QCOMPARE(entries[0].start, 23 * 60 + 10);
   QCOMPARE(entries[0].minutes, 50);
   QCOMPARE(entries[0].text, std::string("sleep"));

   // The morning part belongs to the day it ended on and begins at midnight.
   QCOMPARE(entries[1].date, std::string("2026-09-25"));
   QCOMPARE(entries[1].start, 0);
   QCOMPARE(entries[1].minutes, 450);

   // Both halves carry the line the whole of it was written on.
   QCOMPARE(entries[0].line, 2);
   QCOMPARE(entries[1].line, 2);
}

void TimelogTests::anEntryEndingAtMidnightStaysWithTheDayItRanIn()
{
   const std::vector<Entry> entries = parseEntries(
       "2026-09-26 23:00 +0530: editor: roots: the line cache\n"
       "2026-09-27 00:00 +0530: reading: book: the mythical man month\n"
   );

   QCOMPARE(static_cast<int>(entries.size()), 1);
   QCOMPARE(entries[0].date, std::string("2026-09-26"));
   QCOMPARE(entries[0].start, 23 * 60);
   QCOMPARE(entries[0].minutes, 60);
   QCOMPARE(endedAt(entries[0]), 1440);
   QCOMPARE(clockText(endedAt(entries[0])), std::string("24:00"));
}

void TimelogTests::anEntryMarkedWithThreeAsterisksIsLeftOut()
{
   const std::vector<Entry> entries = parseEntries(
       "2026-09-26 18:40 +0530: health: a run\n"
       "2026-09-26 19:00 +0530: *** stepped away from the desk\n"
       "2026-09-26 23:00 +0530: editor: roots: the line cache\n"
   );

   QCOMPARE(static_cast<int>(entries.size()), 1);
   QCOMPARE(entries[0].text, std::string("editor: roots: the line cache"));
   // The excluded entry still closed what came before it, so the one after it starts where the
   // excluded one was stamped rather than where the run ended.
   QCOMPARE(entries[0].start, 19 * 60);
   QCOMPARE(entries[0].minutes, 240);
}

void TimelogTests::anEntryMarkedWithTwoAsterisksIsCountedAndMarked()
{
   const std::vector<Entry> entries = parseEntries(
       "2026-09-25 18:30 +0530: office: cool: comments rework\n"
       "2026-09-25 21:00 +0530: office: cool: review round ** interrupted\n"
   );

   QCOMPARE(static_cast<int>(entries.size()), 1);
   QVERIFY(entries[0].slack);
   QCOMPARE(entries[0].minutes, 150);
}

namespace
{

// The chains the fixture's configuration names, which is the same list the entry field on the day
// page completes against.
}  // namespace

void TimelogTests::aChoiceMatchesAnywhereAndTheOpeningOnesComeFirst()
{
   const std::vector<std::string> all = { "office: cool", "reading: book", "upkeep: food", "upkeep: care" };

   // What was typed may sit anywhere in a choice, so the second half of a chain finds it.
   QCOMPARE(matching(all, "cool"), std::vector<std::string>({ "office: cool" }));
   // None of these opens with it, so they keep the order they came in.
   QCOMPARE(matching(all, "oo"), std::vector<std::string>({ "office: cool", "reading: book", "upkeep: food" }));

   // The ones that open with it come first, and the rest keep the order they came in.
   QCOMPARE(matching(all, "o"), std::vector<std::string>({ "office: cool", "reading: book", "upkeep: food" }));

   // Nothing typed is everything, and nothing matching is nothing.
   QCOMPARE(matching(all, ""), all);
   QVERIFY(matching(all, "zz").empty());

   // A chain holds a space, so the whole of what is typed is matched rather than a word of it.
   QCOMPARE(matching(all, "keep: ca"), std::vector<std::string>({ "upkeep: care" }));
}

void TimelogTests::aChoiceMatchesTheLettersTypedInOrder()
{
   const std::vector<std::string> all = { "admin: mail", "office: admin", "office: cool", "upkeep: food" };

   // The letters typed may have anything between them, but they stand in the order typed.
   QCOMPARE(matching(all, "offadm"), std::vector<std::string>({ "office: admin" }));
   QVERIFY(matching(all, "admoff").empty());

   // A choice that opens with what was typed comes first, then one that holds it unbroken, then
   // one that holds its letters apart.
   QCOMPARE(matching(all, "adm"), std::vector<std::string>({ "admin: mail", "office: admin" }));
   QCOMPARE(matching(all, "ocl"), std::vector<std::string>({ "office: cool" }));
   QCOMPARE(matching(all, "fo"), std::vector<std::string>({ "upkeep: food", "office: cool" }));

   // Case is ignored until a capital is typed.
   QCOMPARE(matching({ "Office: cool" }, "offc"), std::vector<std::string>({ "Office: cool" }));
   QVERIFY(matching({ "office: cool" }, "Offc").empty());
}

void TimelogTests::aTagComesBeforeTheChainsUnderIt()
{
   std::vector<std::string> all = { "audit", "admin: review", "admin-old", "Admin: mail: inbox", "admin", "admin: mail", "Beta" };
   std::sort(all.begin(), all.end(), chainBefore);
   QCOMPARE(all, std::vector<std::string>({ "admin", "admin: mail", "Admin: mail: inbox", "admin: review", "admin-old", "audit", "Beta" }));

   // Two that read the same but for case still have an order, so a sort is the same every time.
   QVERIFY(chainBefore("Admin", "admin"));
   QVERIFY(!chainBefore("admin", "Admin"));
   QVERIFY(!chainBefore("admin", "admin"));
}

void TimelogTests::durationsReadWithAColon()
{
   QCOMPARE(spanText(126), std::string("2h:06m"));
   QCOMPARE(spanText(80), std::string("1h:20m"));
   QCOMPARE(spanText(45), std::string("45m"));
   QCOMPARE(spanText(60), std::string("1h:00m"));
   QCOMPARE(spanText(0), std::string("0m"));
}

void TimelogTests::midnightAtTheEndOfADayReadsAsTwentyFour()
{
   QCOMPARE(clockText(0), std::string("00:00"));
   QCOMPARE(clockText(9 * 60 + 5), std::string("09:05"));
   QCOMPARE(clockText(1440), std::string("24:00"));
}

void TimelogTests::anEntryIsFiledUnderTheLongestTagItSitsUnder()
{
   const std::vector<std::string> tags = { "office", "office: cool", "upkeep: food" };
   std::string tag;
   std::string description;

   splitEntry("office: cool: tile cache", tags, &tag, &description);
   QCOMPARE(tag, std::string("office: cool"));
   QCOMPARE(description, std::string("tile cache"));

   // An entry that is the tag itself has nothing left to describe it.
   splitEntry("office: cool", tags, &tag, &description);
   QCOMPARE(tag, std::string("office: cool"));
   QCOMPARE(description, std::string());

   // The shorter tag still covers what the longer one does not.
   splitEntry("office: other: a thing", tags, &tag, &description);
   QCOMPARE(tag, std::string("office"));
   QCOMPARE(description, std::string("other: a thing"));

   // A tag matches whole pieces, so this one is covered by none of them and stands as it was
   // written.
   splitEntry("officework: a name that only looks like office", tags, &tag, &description);
   QCOMPARE(tag, std::string());
   QCOMPARE(description, std::string("officework: a name that only looks like office"));
}

void TimelogTests::aLengthIsWrittenAsHoursAndMinutes()
{
   QCOMPARE(durationText(0), std::string("00:00"));
   QCOMPARE(durationText(95), std::string("01:35"));

   // A week holds more than a day, so the hours run past twenty-four rather than round.
   QCOMPARE(durationText(2766), std::string("46:06"));
}

void TimelogTests::whatAnEntryWouldBeWorthIsTheGapFromTheLastStamp()
{
   const std::vector<Entry> entries = parseEntries(
       "2026-09-27 09:00 +0000: office: cool: a thing\n"
       "2026-09-27 12:00 +0000: office: cool: another\n"
   );

   QCOMPARE(sinceLast(entries, "2026-09-27", 12 * 60), 0);
   QCOMPARE(sinceLast(entries, "2026-09-27", 19 * 60 + 48), 468);

   // The gap runs across the days between, so an entry saved the next morning says how long the
   // night was rather than starting again at midnight.
   QCOMPARE(sinceLast(entries, "2026-09-28", 8 * 60), 1200);

   // A log with nothing in it, and a clock the log has already run past, both come to nothing.
   QCOMPARE(sinceLast({}, "2026-09-27", 600), 0);
   QCOMPARE(sinceLast(entries, "2026-09-27", 60), 0);
}

void TimelogTests::aWeekBelongsToTheYearItsThursdayFallsIn()
{
   QCOMPARE(weekNumber("2026-09-21"), 39);
   QCOMPARE(weekNumber("2026-09-27"), 39);

   // 1 January 2026 is a Thursday, so its week is the first of that year and the Monday before it
   // belongs to 2026 as well.
   QCOMPARE(weekNumber("2026-01-01"), 1);
   QCOMPARE(weekNumber("2025-12-29"), 1);

   // 1 January 2027 is a Friday, so the Thursday of its week is still in 2026.
   QCOMPARE(weekNumber("2027-01-01"), 53);
}

void TimelogTests::theLogReadsAsWeeksAndDaysNewestFirst()
{
   const std::vector<SheetWeek> sheet = sheetOf(fixtureEntries(), fixtureConfig().chains());

   // The fixture runs from Thursday to Sunday of one week, so there is one panel.
   QCOMPARE(static_cast<int>(sheet.size()), 1);
   QCOMPARE(sheet.front().title, std::string("Week 39 - September 21, 2026 to September 27, 2026"));
   QCOMPARE(sheet.front().first, std::string("2026-09-21"));
   QCOMPARE(sheet.front().last, std::string("2026-09-27"));

   const std::vector<SheetDay> &days = sheet.front().days;
   QCOMPARE(static_cast<int>(days.size()), 3);
   QCOMPARE(days[0].date, std::string("2026-09-26"));
   QCOMPARE(days[0].label, std::string("Sep 26, 2026"));
   QCOMPARE(days[1].date, std::string("2026-09-25"));
   QCOMPARE(days[2].date, std::string("2026-09-24"));

   // The last entry of the log ended exactly at midnight, so it is the last of the day it ran in
   // and the twenty-seventh holds nothing at all.
   const SheetEntry &last = days[0].entries.back();
   QCOMPARE(last.description, std::string("the mythical man month"));
   QCOMPARE(last.minutes, 60);
}

void TimelogTests::aDayAddsUpTheStretchesItsStampsMeasure()
{
   const std::vector<SheetWeek> sheet = sheetOf(fixtureEntries(), fixtureConfig().chains());
   const SheetWeek &week = sheet.front();

   // The night before the twenty-sixth is split at midnight: half an hour of it is the last of
   // the twenty-fifth and seven hours of it are the first of the twenty-sixth.
   QCOMPARE(week.days[0].entries.front().minutes, 420);
   QCOMPARE(week.days[1].entries.back().minutes, 30);

   // An entry marked with three asterisks is left out, and the entry after it measures from the
   // stamp of the line above it regardless.
   QCOMPARE(static_cast<int>(week.days[0].entries.size()), 11);

   QCOMPARE(week.days[0].minutes, 1420);
   QCOMPARE(week.days[1].minutes, 1440);
   QCOMPARE(week.days[2].minutes, 50);
   QCOMPARE(week.minutes, 2910);
   QCOMPARE(durationText(week.minutes), std::string("48:30"));

   // A tag is taken off the front of what is drawn, and an entry no configured tag covers keeps
   // the whole of its text.
   const SheetEntry &cache = week.days[0].entries[4];
   QCOMPARE(cache.tag, std::string("office: cool"));
   QCOMPARE(cache.description, std::string("tile cache"));
   const SheetEntry &walk = week.days[1].entries[7];
   QCOMPARE(walk.tag, std::string());
   QCOMPARE(walk.description, std::string("health: a walk"));
}

void TimelogTests::aServerIsNamedForACategory()
{
   const ServerTarget *office = fixtureConfig().serverFor("office");
   QVERIFY(office != nullptr);
   QCOMPARE(office->url, std::string("https://example.invalid/timesheet"));
   QCOMPARE(office->method, std::string("POST"));
   QCOMPARE(office->authHeader, std::string("$TIMELOG_OFFICE_TOKEN"));

   // A category the configuration says nothing about has nowhere to send a report.
   QVERIFY(fixtureConfig().serverFor("reading") == nullptr);
}

void TimelogTests::aWeekGathersItsMinutesUnderTheFirstPieceOfEachChain()
{
   const std::vector<SheetWeek> sheet = sheetOf(fixtureEntries(), fixtureConfig().chains());
   const std::vector<TopTotal> totals = topTotals(sheet.front().days);

   // Only the first piece counts, so everything under office is office however deep it was
   // written, and the names the log used stand for themselves where the configuration lists none.
   QCOMPARE(static_cast<int>(totals.size()), 7);
   QCOMPARE(totals[0].name, std::string("office"));
   QCOMPARE(totals[0].minutes, 1040);
   QCOMPARE(totals[1].name, std::string("sleep"));
   QCOMPARE(totals[1].minutes, 950);

   // "officework" only looks like office, and a name is a whole piece, so it stands on its own.
   QCOMPARE(totals.back().name, std::string("officework"));
   QCOMPARE(totals.back().minutes, 75);

   // Longest first, all the way down.
   for (size_t at = 1; at < totals.size(); ++at)
      QVERIFY(totals[at - 1].minutes >= totals[at].minutes);

   // The lines are the week, so they add up to what the week says it came to.
   int whole = 0;
   for (const auto &one : totals) whole += one.minutes;
   QCOMPARE(whole, sheet.front().minutes);

   // A week with nothing in it has nothing under it either.
   QVERIFY(topTotals({}).empty());
}

void TimelogTests::aDayGathersOnlyItsOwnMinutes()
{
   const SheetDay day = sheetOf(fixtureEntries(), fixtureConfig().chains()).front().days.front();
   const std::vector<TopTotal> totals = topTotals({ day });

   QCOMPARE(static_cast<int>(totals.size()), 6);
   QCOMPARE(totals[0].name, std::string("office"));
   QCOMPARE(totals[0].minutes, 475);

   int whole = 0;
   for (const auto &one : totals) whole += one.minutes;
   QCOMPARE(whole, day.minutes);
}

void TimelogTests::eachTagIsCountedWeekByWeek()
{
   const std::vector<SheetWeek> sheet = sheetOf(fixtureEntries(), fixtureConfig().chains());
   const std::vector<std::string> mondays = weeksOfYear(2026);

   // The year runs from the week of its first Thursday to the week of its last, so 2026, which
   // opens on a Thursday, has 53 and starts in December.
   QCOMPARE(static_cast<int>(mondays.size()), 53);
   QCOMPARE(mondays.front(), std::string("2025-12-29"));
   QCOMPARE(mondays.back(), std::string("2026-12-28"));
   QCOMPARE(static_cast<int>(weeksOfYear(2025).size()), 52);

   const std::vector<TagWeeks> rows = tagWeeks(sheet, fixtureConfig().chains(), mondays);

   // One row a category, in the order the configuration lists them.
   QCOMPARE(static_cast<int>(rows.size()), 3);
   QCOMPARE(rows[0].name, std::string("office"));
   QCOMPARE(rows[2].name, std::string("upkeep"));

   // A category is what the week came to under its first piece, whichever chain an entry sits
   // under.
   const auto at = static_cast<size_t>(std::find(mondays.begin(), mondays.end(), sheet.front().first) - mondays.begin());
   QCOMPARE(rows[0].minutes[at], topTotals(sheet.front().days)[0].minutes);
   QVERIFY(rows[0].entries[at] > 0);

   // A week nothing was logged in comes to nothing under every tag.
   for (const auto &row : rows)
   {
      QCOMPARE(row.minutes.front(), 0);
      QCOMPARE(row.entries.front(), 0);
   }
}

void TimelogTests::aCategoryIsSplitByTheLastPieceOfItsTags()
{
   const std::vector<std::string> tags = { "admin: foo: bar: baz", "admin: mail", "office" };
   const std::vector<Entry> entries = parseEntries(
       "2026-09-21 09:00 +0530: start\n"
       "2026-09-21 10:00 +0530: admin: foo: bar: baz: filed the claims\n"
       "2026-09-21 10:30 +0530: admin: mail: answered\n"
       "2026-09-21 12:30 +0530: admin: foo: bar: baz: more claims\n"
       "2026-09-21 13:00 +0530: admin: a call\n"
   );
   const std::vector<std::string> mondays = weeksOfYear(2026);
   const auto at = static_cast<size_t>(std::find(mondays.begin(), mondays.end(), "2026-09-21") - mondays.begin());

   const std::vector<TagWeeks> rows = tagWeeks(sheetOf(entries, tags), tags, mondays);
   QCOMPARE(static_cast<int>(rows.size()), 2);
   QCOMPARE(rows[0].name, std::string("admin"));

   // The last piece of the tag names the part, the largest first, and an entry no tag covers
   // counts under the name of its category. Equal parts stand in alphabetical order.
   const std::vector<TagWeeks> &parts = rows[0].parts;
   QCOMPARE(static_cast<int>(parts.size()), 3);
   QCOMPARE(parts[0].name, std::string("baz"));
   QCOMPARE(parts[0].minutes[at], 180);
   QCOMPARE(parts[0].entries[at], 2);
   QCOMPARE(parts[1].name, std::string("admin"));
   QCOMPARE(parts[1].minutes[at], 30);
   QCOMPARE(parts[2].name, std::string("mail"));
   QCOMPARE(parts[2].minutes[at], 30);

   // The parts add up to their category, and a category nothing was logged under has none.
   int whole = 0;
   for (const auto &part : parts) whole += part.minutes[at];
   QCOMPARE(whole, rows[0].minutes[at]);
   QVERIFY(rows[1].parts.empty());
}

void TimelogTests::aServerIsMarkedForSubmitting()
{
   const ServerTarget *target = fixtureConfig().submitTarget();
   QVERIFY(target != nullptr);
   QCOMPARE(target->category, std::string("office"));

   // A configuration that marks none submits nothing at all.
   std::string trouble;
   const Config quiet = parseConfig("[server.office]\nurl = \"https://example.invalid/t\"\n", &trouble);
   QVERIFY(trouble.empty());
   QCOMPARE(static_cast<int>(quiet.servers.size()), 1);
   QVERIFY(quiet.submitTarget() == nullptr);
}

void TimelogTests::aValueOpeningWithADollarIsReadFromTheEnvironment()
{
   qputenv("TIMELOG_TEST_TOKEN", "Bearer a-secret");

   // An ordinary value stands for itself.
   QCOMPARE(fromEnvironment("Bearer written-out"), std::string("Bearer written-out"));
   QCOMPARE(fromEnvironment(""), std::string());
   QCOMPARE(fromEnvironment("$"), std::string("$"));

   // A value opening with a dollar stands for what the environment holds under that name, so the
   // token itself never has to sit in the file.
   QCOMPARE(fromEnvironment("$TIMELOG_TEST_TOKEN"), std::string("Bearer a-secret"));

   // A name the environment does not hold stands for nothing, rather than for its own text.
   qunsetenv("TIMELOG_TEST_MISSING");
   QCOMPARE(fromEnvironment("$TIMELOG_TEST_MISSING"), std::string());

   qunsetenv("TIMELOG_TEST_TOKEN");
}

void TimelogTests::theReportStripsTheCategoryAndSortsLongestFirst()
{
   const Report report =
       buildReport(fixtureConfig(), fixtureEntries(), "office", "2026-09-25", "2026-09-26");

   QCOMPARE(static_cast<int>(report.days.size()), 2);
   QCOMPARE(report.url, std::string("https://example.invalid/timesheet"));

   // An entry keeps its own words. Only the category is taken off the front, so the report says
   // what was done rather than which task it was filed under.
   const ReportDay &first = report.days[0];
   QCOMPARE(first.date, std::string("2026-09-25"));
   QCOMPARE(static_cast<int>(first.lines.size()), 3);
   QCOMPARE(first.lines[0].text, std::string("cool: comments rework"));
   QVERIFY(first.body.find("cool: tile cache") != std::string::npos);
   QVERIFY(first.body.find("4:50 cool: comments rework") != std::string::npos);

   int total = 0;
   for (const auto &line : first.lines) total += line.minutes;
   QCOMPARE(total, 565);

   // Longest first, so the line that took the day is the one read first.
   for (size_t at = 1; at < first.lines.size(); ++at)
      QVERIFY(first.lines[at - 1].minutes >= first.lines[at].minutes);

   // "officework" never reaches the report, because it is not under office.
   QVERIFY(report.days[1].body.find("officework") == std::string::npos);
}

void TimelogTests::aReportGoesOnTheWireAsAFieldADay()
{
   const Report report = buildReport(fixtureConfig(), fixtureEntries(), "office", "2026-09-24", "2026-09-27");
   const std::vector<ReportField> fields = reportFields(report);

   // Four days were asked for and two of them have office on them, so two fields go on the wire.
   // A day the period has nothing on is not sent as an empty field.
   QCOMPARE(static_cast<int>(fields.size()), 2);
   QCOMPARE(fields[0].name, std::string("2026-09-25"));
   QCOMPARE(fields[0].value, std::string("4:50 cool: comments rework\n2:45 cool: tile cache\n1:50 cool: review round ** interrupted"));
   QCOMPARE(fields[1].name, std::string("2026-09-26"));
   QVERIFY(fields[1].value.find("cool: ") != std::string::npos);

   // A day is one field however many lines it holds, and the lines are joined with newlines.
   QVERIFY(fields[0].value.find('\n') != std::string::npos);

   // The body pairs each name with its value and joins the pairs with an ampersand. A colon, a
   // space and a newline are none of them unreserved, so each is written out as a percent and two
   // digits.
   QCOMPARE(percentEncoded("9:25 cool"), std::string("9%3A25%20cool"));
   QCOMPARE(percentEncoded("a\nb"), std::string("a%0Ab"));
   QCOMPARE(percentEncoded("2026-09-25"), std::string("2026-09-25"));
   const std::string body = formBody(fields);
   QVERIFY(body.find("2026-09-25=4%3A50%20cool%3A%20comments%20rework") == 0);
   QVERIFY(body.find("&2026-09-26=") != std::string::npos);
   // A colon, a space and a newline are none of them unreserved, so each is written out.
   QVERIFY(body.find("%0A") != std::string::npos);
}

void TimelogTests::aPeriodWithNothingInItSendsNothing()
{
   // A week the log says nothing about for this category.
   const Report quiet = buildReport(fixtureConfig(), fixtureEntries(), "office", "2026-08-01", "2026-08-07");
   QCOMPARE(static_cast<int>(quiet.days.size()), 0);
   QVERIFY(reportFields(quiet).empty());
   QCOMPARE(formBody(reportFields(quiet)), std::string());

   // A category the log holds nothing under does the same over a period that is otherwise busy.
   const Report none = buildReport(fixtureConfig(), fixtureEntries(), "gardening", "2026-09-24", "2026-09-27");
   QVERIFY(reportFields(none).empty());
}

void TimelogTests::wordsLongerThanALineAreCutShortOnlyInTheReport()
{
   // Words of exactly 255 characters fit on a line and go as they are. Words longer than that
   // keep their first 251 characters and end in " ...", which makes 255 again. A character
   // written in two bytes counts once, and the cut never falls inside it.
   const std::string fits = "cool: " + std::string(249, 'a');
   const std::string longer = "cool: " + std::string(300, 'b');
   const std::string wide = "cool: " + std::string(244, 'c') + "\xc3\xa9\xc3\xa9" + std::string(50, 'd');
   std::vector<Entry> entries;
   entries.push_back(Entry { 1, "2026-09-25", 540, 60, "office: " + fits, false });
   entries.push_back(Entry { 2, "2026-09-25", 600, 30, "office: " + longer, false });
   entries.push_back(Entry { 3, "2026-09-25", 630, 20, "office: " + wide, false });
   // Two entries that read the same once cut share a line and add up their time.
   entries.push_back(Entry { 4, "2026-09-25", 650, 10, "office: " + longer + " and more", false });

   const Report report = buildReport(fixtureConfig(), entries, "office", "2026-09-25", "2026-09-25");
   QCOMPARE(static_cast<int>(report.days.size()), 1);
   const std::vector<ReportLine> &lines = report.days[0].lines;
   QCOMPARE(static_cast<int>(lines.size()), 3);

   QCOMPARE(lines[0].text, fits);
   QCOMPARE(lines[1].text, longer.substr(0, 251) + " ...");
   QCOMPARE(lines[1].minutes, 40);
   QCOMPARE(lines[2].text, "cool: " + std::string(244, 'c') + "\xc3\xa9" + " ...");
   QCOMPARE(QString::fromStdString(lines[2].text).size(), 255);

   // The log keeps every entry whole. Only what is sent is cut.
   QCOMPARE(entries[1].text, "office: " + longer);
}

// A host on the loopback that takes one request, remembers what it was asked, and answers with
// the status it was built for. It is a few lines of HTTP rather than a library, because all the
// test needs to know is what actually went over the connection.
class OneRequest : public QObject
{
   Q_OBJECT

   public:
   explicit OneRequest(int status = 200)
       : theStatus(status)
   {
      connect(&theServer, &QTcpServer::newConnection, this, &OneRequest::take);
      theServer.listen(QHostAddress::LocalHost, 0);
   }

   quint16 port() const
   {
      return theServer.serverPort();
   }

   QByteArray head;
   QByteArray body;
   bool arrived = false;

   // The value of a header of the request, found without caring about its case.
   QByteArray header(const QByteArray &name) const
   {
      for (const QByteArray &line : head.split('\n'))
      {
         const qsizetype colon = line.indexOf(':');
         if (colon < 0) continue;
         if (line.left(colon).trimmed().toLower() != name.toLower()) continue;
         return line.mid(colon + 1).trimmed();
      }
      return QByteArray();
   }

   QByteArray firstLine() const
   {
      return head.split('\n').value(0).trimmed();
   }

   private slots:
   void take()
   {
      QTcpSocket *socket = theServer.nextPendingConnection();
      connect(socket, &QTcpSocket::readyRead, this, [this, socket]
              {
         theHeld += socket->readAll();
         const qsizetype gap = theHeld.indexOf("\r\n\r\n");
         if (gap < 0) return;

         const QByteArray headers = theHeld.left(gap);
         const QByteArray rest = theHeld.mid(gap + 4);
         qsizetype wanted = 0;
         for (const QByteArray &line : headers.split('\n'))
            if (line.toLower().startsWith("content-length:")) wanted = line.mid(15).trimmed().toLongLong();
         if (rest.size() < wanted) return;

         head = headers;
         body = rest.left(wanted);
         arrived = true;

         const QByteArray said = theStatus == 200 ? "OK" : "Internal Server Error";
         socket->write("HTTP/1.1 " + QByteArray::number(theStatus) + " " + said + "\r\nContent-Length: 2\r\nConnection: close\r\n\r\nok");
         socket->flush();
         socket->disconnectFromHost(); });
   }

   private:
   QTcpServer theServer;
   QByteArray theHeld;
   int theStatus;
};

namespace
{

// The fields of the office report over the four days the fixture covers.
std::vector<ReportField> officeFields()
{
   return reportFields(buildReport(fixtureConfig(), fixtureEntries(), "office", "2026-09-24", "2026-09-27"));
}

ServerTarget targetAt(quint16 port)
{
   ServerTarget target;
   target.category = "office";
   target.url = QStringLiteral("http://127.0.0.1:%1/timesheet").arg(port).toStdString();
   target.method = "POST";
   target.authHeader = "$TIMELOG_TEST_TOKEN";
   return target;
}

}  // namespace

void TimelogTests::aReportGoesOverTheWireAsOneForm()
{
   OneRequest host;
   QVERIFY2(host.port() != 0, "nothing could be listened on");
   qputenv("TIMELOG_TEST_TOKEN", "Bearer a-secret");

   Submitter sender;
   QSignalSpy finished(&sender, &Submitter::done);
   sender.send(targetAt(host.port()), officeFields());
   QVERIFY2(finished.wait(10000), "the request never came back");

   // What went out: the method and the path of the configuration, the form content type, and the
   // header built from the environment rather than from the file.
   QVERIFY(host.arrived);
   QCOMPARE(host.firstLine(), QByteArray("POST /timesheet HTTP/1.1"));
   QCOMPARE(host.header("Authorization"), QByteArray("Bearer a-secret"));
   QCOMPARE(host.header("Content-Type"), QByteArray("application/x-www-form-urlencoded"));
   QVERIFY(host.body.startsWith("2026-09-25=4%3A50%20cool%3A%20comments%20rework"));
   QVERIFY(host.body.contains("&2026-09-26="));
   QCOMPARE(static_cast<qsizetype>(host.header("Content-Length").toInt()), host.body.size());

   // What came back.
   QCOMPARE(finished.first().at(0).toBool(), true);
   QCOMPARE(finished.first().at(1).toInt(), 200);
   QVERIFY(!sender.running());

   qunsetenv("TIMELOG_TEST_TOKEN");
}

void TimelogTests::aFarEndThatRefusesIsNeverCalledSent()
{
   OneRequest host(500);
   QVERIFY(host.port() != 0);

   Submitter sender;
   QSignalSpy finished(&sender, &Submitter::done);
   sender.send(targetAt(host.port()), officeFields());
   QVERIFY(finished.wait(10000));

   // The form still arrived, and it is still not sent, because the far end said it was not.
   QVERIFY(host.arrived);
   QCOMPARE(finished.first().at(0).toBool(), false);
   QCOMPARE(finished.first().at(1).toInt(), 500);
   QVERIFY(!finished.first().at(2).toString().isEmpty());
}

void TimelogTests::anAddressNothingAnswersOnComesBackAsAnError()
{
   // A port that was listened on and then given up, so nothing is behind it.
   quint16 port = 0;
   {
      QTcpServer idle;
      idle.listen(QHostAddress::LocalHost, 0);
      port = idle.serverPort();
   }
   QVERIFY(port != 0);

   Submitter sender;
   QSignalSpy finished(&sender, &Submitter::done);
   sender.send(targetAt(port), officeFields());
   QVERIFY2(finished.wait(10000), "an address nothing answers on left the request hanging");

   QCOMPARE(finished.first().at(0).toBool(), false);
   QCOMPARE(finished.first().at(1).toInt(), 0);
   QVERIFY(!finished.first().at(2).toString().isEmpty());
}

void TimelogTests::aTargetWithNoAddressNeverOpensAConnection()
{
   ServerTarget target;
   target.category = "office";

   Submitter sender;
   QSignalSpy finished(&sender, &Submitter::done);
   sender.send(target, officeFields());

   // It is answered on the spot rather than over the wire, so there is nothing to wait for.
   QCOMPARE(finished.count(), 1);
   QCOMPARE(finished.first().at(0).toBool(), false);
   QCOMPARE(finished.first().at(1).toInt(), 0);
   QVERIFY(!sender.running());
}

void TimelogTests::writingAnEntryPutsItOnTheEndOfTheLog()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();
   const int before = static_cast<int>(store.entries().size());

   QVERIFY(store.write("office: cool: the tile cache", "2026-09-27 12:00 +0530"));

   // The line closes what came before it, so the log gains one entry and the day gains its time.
   QCOMPARE(static_cast<int>(store.entries().size()), before + 1);
   const Entry &last = store.entries().back();
   QCOMPARE(last.text, std::string("office: cool: the tile cache"));
   QCOMPARE(last.date, std::string("2026-09-27"));
   QCOMPARE(endedAt(last), 12 * 60);
}

void TimelogTests::tasksTickedTogetherShareAnEntry()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));
   Store store(room.path().toStdString());
   store.reload();
   const auto lastLine = [&room]
   {
      std::ifstream file(room.filePath("log.txt").toStdString());
      std::string line, last;
      while (std::getline(file, line))
         if (!line.empty()) last = line;
      return last;
   };

   const int first = store.writeTicked("office: cool: the tile cache", "2026-09-27 12:00 +0530", 0);
   QVERIFY(first > 0);
   const int before = static_cast<int>(store.entries().size());

   // Ticked the same minute: the words go on the end of the line.
   QCOMPARE(store.writeTicked("office: cool: the sidebar", "2026-09-27 12:00 +0530", 0), first);
   // A minute later, but the line is named as the one just written.
   QCOMPARE(store.writeTicked("office: cool: a review", "2026-09-27 12:01 +0530", first), first);
   // Other tags under the same first one keep them, after the first tag.
   QCOMPARE(store.writeTicked("office: lo: a crash", "2026-09-27 12:01 +0530", first), first);
   QCOMPARE(lastLine(), std::string("2026-09-27 12:00 +0530: office: cool: the tile cache, the sidebar, a review, lo: a crash"));

   // One entry holds them all, and it keeps the stretch the first tick measured.
   QCOMPARE(static_cast<int>(store.entries().size()), before);
   QCOMPARE(endedAt(store.entries().back()), 12 * 60);
}

void TimelogTests::aTaskTickedApartOrUnderAnotherCategoryHasALineOfItsOwn()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));
   Store store(room.path().toStdString());
   store.reload();

   const int first = store.writeTicked("office: cool: the tile cache", "2026-09-27 12:00 +0530", 0);
   // Another first tag, though ticked the same minute.
   const int other = store.writeTicked("upkeep: food: lunch", "2026-09-27 12:00 +0530", first);
   QCOMPARE(other, first + 1);
   // The same first tag, but a minute later and with no recent line named.
   const int later = store.writeTicked("upkeep: food: the dishes", "2026-09-27 12:01 +0530", 0);
   QCOMPARE(later, other + 1);
   // A recent line that is no longer the last one takes nothing.
   const int dishes = store.writeTicked("upkeep: food: the dishes", "2026-09-27 12:02 +0530", other);
   QCOMPARE(dishes, later + 1);

   // A line held out of the totals takes nothing either.
   QVERIFY(store.write("upkeep: *** stepped away", "2026-09-27 12:03 +0530"));
   QCOMPARE(store.writeTicked("upkeep: food: lunch", "2026-09-27 12:03 +0530", dishes + 1), dishes + 2);
}

void TimelogTests::editingAnEntryLeavesItsStampAlone()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();

   QVERIFY(store.edit(16, "office: cool: the comment threads"));

   const Entry *held = nullptr;
   for (const auto &one : store.entries())
      if (one.line == 16) held = &one;
   QVERIFY(held != nullptr);
   QCOMPARE(held->text, std::string("office: cool: the comment threads"));
   // Only the words changed, so the entry still measures the stretch it measured.
   QCOMPARE(held->minutes, 190);
}

void TimelogTests::removingAnEntryGivesItsTimeToTheOneAfterIt()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();
   const auto minutesOf = [](const Store &held, const std::string &prefix)
   {
      int total = 0;
      for (const auto &one : held.entries())
         if (one.date == "2026-09-26" && matches(one.text, prefix)) total += one.minutes;
      return total;
   };

   QCOMPARE(minutesOf(store, "reading"), 125);
   QCOMPARE(minutesOf(store, "upkeep: care"), 30);

   // Line 14 is the hour and five minutes of reading. Taking it out hands that time to the line
   // under it, which is the half hour spent on the plants.
   QVERIFY(store.remove(14));

   QCOMPARE(minutesOf(store, "reading"), 60);
   QCOMPARE(minutesOf(store, "upkeep: care"), 95);
}

void TimelogTests::tasksStandUnderTheirCategoryInAlphabeticalOrder()
{
   const auto tasks = parseTasks(
       "upkeep: food: buy groceries\n"
       "# a note, not a task\n"
       "x office: send the report\n"
       "goal: office: cool: land the comments panel\n"
       "[2] office: cool: review the patch\n"
       "\n"
       "upkeep: care: call the dentist\n"
       "2026-11-02 09:00 goal: office: speed up the sidebar\n"
       "office: cool: answer the comments\n"
       "run 5k\n"
   );
   QCOMPARE(tasks.size(), size_t(8));
   QVERIFY(tasks[1].done);
   QCOMPARE(tasks[1].text, std::string("office: send the report"));
   QVERIFY(tasks[2].goal);
   QCOMPARE(tasks[2].text, std::string("office: cool: land the comments panel"));
   QCOMPARE(tasks[3].text, std::string("office: cool: review the patch"));
   QCOMPARE(tasks[5].created, std::string("2026-11-02 09:00"));

   // The task with no tags comes first, as its first tag is empty. A task belongs to the goal
   // above it, and the one above every goal to none.
   const auto groups = groupTasks(tasks);
   QCOMPARE(groups.size(), size_t(3));
   QCOMPARE(groups[0].category, std::string());
   QCOMPARE(groups[1].category, std::string("office"));
   QCOMPARE(groups[1].loose.size(), size_t(1));
   QVERIFY(groups[1].loose[0].done);
   QCOMPARE(groups[1].goals.size(), size_t(2));
   QCOMPARE(groups[1].goals[0].tasks.size(), size_t(1));
   QCOMPARE(groups[1].goals[0].tasks[0].text, std::string("office: cool: review the patch"));
   QCOMPARE(groups[1].goals[1].tasks[0].text, std::string("office: cool: answer the comments"));
   QCOMPARE(groups[2].category, std::string("upkeep"));
   QCOMPARE(groups[2].loose.size(), size_t(2));
}

void TimelogTests::theLastColonAndSpaceSeparateTheTagsFromTheTask()
{
   const std::vector<std::string> tags = { "office", "cool" };
   QCOMPARE(taskTags("office: cool: review the patch"), tags);
   QCOMPARE(taskEntry("office: cool: review the patch"), std::string("review the patch"));
   QCOMPARE(taskEntry("office: cool: half past 3:15"), std::string("half past 3:15"));
   QVERIFY(taskTags("run 5k").empty());
   QCOMPARE(taskEntry("run 5k"), std::string("run 5k"));
}

void TimelogTests::aNewTaskJoinsTheOthersOfItsCategory()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "office: one\nupkeep: two\noffice: three\nreading: four\n";
   }

   QVERIFY(addTask(files, "tasks.txt", "office: five"));
   QVERIFY(addTask(files, "tasks.txt", "exercise: six"));

   std::vector<std::string> said;
   for (const auto &task : readTasks(path)) said.push_back(task.text);
   const std::vector<std::string> wanted = { "office: one", "upkeep: two", "office: three", "office: five", "reading: four", "exercise: six" };
   QCOMPARE(said, wanted);
}

void TimelogTests::aNewTaskGoesToTheEndOfTheFirstOpenGoal()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "office: loose\nx goal: office: done\ngoal: office: first\noffice: one\nupkeep: two\ngoal: office: second\n";
   }
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   QVERIFY(addTask(files, "tasks.txt", "office: cool: three"));
   QVERIFY(addGoal(files, "tasks.txt", "office: third", "2026-11-02 09:00"));
   QCOMPARE(read(), std::string("office: loose\nx goal: office: done\ngoal: office: first\noffice: one\noffice: cool: three\nupkeep: two\n"
                                "goal: office: second\n2026-11-02 09:00 goal: office: third\n"));

   // With no open goal, a task stays ahead of the goals of its first tag.
   {
      std::ofstream file(path);
      file << "goal: office: first\noffice: one\n";
   }
   QVERIFY(setTaskDone(files, "tasks.txt", 1, true));
   QVERIFY(addTask(files, "tasks.txt", "office: two"));
   QCOMPARE(read(), std::string("office: two\nx goal: office: first\noffice: one\n"));
}

void TimelogTests::aGoalPutOffForLaterKeepsItsTasks()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "goal: office: first\noffice: one\n2026-11-02 09:00 goal: office: second\noffice: two\n";
   }
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   QVERIFY(setGoalLater(files, "tasks.txt", 1, true));
   QCOMPARE(read(), std::string("goal: later: office: first\noffice: one\n2026-11-02 09:00 goal: office: second\noffice: two\n"));
   const auto groups = groupTasks(readTasks(path));
   QVERIFY(groups[0].goals[0].goal.later);
   QCOMPARE(groups[0].goals[0].tasks[0].text, std::string("office: one"));
   QVERIFY(!groups[0].goals[1].goal.later);

   // A new task goes to the first open goal on the same side.
   QVERIFY(addTask(files, "tasks.txt", "office: three"));
   QVERIFY(addTask(files, "tasks.txt", "office: four", std::string(), true));
   QCOMPARE(read(), std::string("goal: later: office: first\noffice: one\noffice: four\n2026-11-02 09:00 goal: office: second\noffice: two\noffice: three\n"));

   QVERIFY(setGoalLater(files, "tasks.txt", 1, false));
   QVERIFY(!setGoalLater(files, "tasks.txt", 2, true));
   QCOMPARE(read().substr(0, 20), std::string("goal: office: first\n"));
}

void TimelogTests::aTaskMovesUnderAnotherGoalOfItsCategory()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "goal: office: first\noffice: one\nupkeep: two\ngoal: office: second\noffice: three\n";
   }
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   // Three goes to the top of the first goal, and one goes to the end of the second.
   QVERIFY(moveTask(files, "tasks.txt", 5, 1, true));
   QCOMPARE(read(), std::string("goal: office: first\noffice: three\noffice: one\nupkeep: two\ngoal: office: second\n"));
   QVERIFY(moveTask(files, "tasks.txt", 3, 5, true));
   QCOMPARE(read(), std::string("goal: office: first\noffice: three\nupkeep: two\ngoal: office: second\noffice: one\n"));

   // A task goes ahead of every goal and so belongs to none, and does not go under another tag.
   QVERIFY(moveTask(files, "tasks.txt", 2, 1, false));
   QCOMPARE(read(), std::string("office: three\ngoal: office: first\nupkeep: two\ngoal: office: second\noffice: one\n"));
   QVERIFY(!moveTask(files, "tasks.txt", 1, 3, true));
   QVERIFY(!moveTask(files, "tasks.txt", 2, 4, true));
}

void TimelogTests::aGoalMovesWithItsTasks()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "office: loose\ngoal: office: first\noffice: one\nupkeep: two\ngoal: office: second\noffice: three\noffice: four\n";
   }
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   // The office lines change places among the lines they held, so upkeep stays on line four.
   QVERIFY(moveGoal(files, "tasks.txt", 5, 2));
   QCOMPARE(read(), std::string("office: loose\ngoal: office: second\noffice: three\nupkeep: two\noffice: four\ngoal: office: first\noffice: one\n"));
   QVERIFY(!moveGoal(files, "tasks.txt", 3, 2));
}

void TimelogTests::tickingAndRewordingATaskChangesOnlyItsLine()
{
   QTemporaryDir room;
   const std::string path = room.filePath("tasks.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "office: one\nupkeep: two\n";
   }

   QVERIFY(setTaskDone(files, "tasks.txt", 2, true));
   QVERIFY(editTask(files, "tasks.txt", 2, "upkeep: care: two, done"));
   QCOMPARE(readTasks(path)[1].text, std::string("upkeep: care: two, done"));
   QVERIFY(readTasks(path)[1].done);
   QVERIFY(setTaskDone(files, "tasks.txt", 2, false));
   QVERIFY(!readTasks(path)[1].done);
   QVERIFY(removeTask(files, "tasks.txt", 1));
   QCOMPARE(readTasks(path).size(), size_t(1));
}

void TimelogTests::aDoneLineKeepsTheTimeItWasClosed()
{
   QTemporaryDir room;
   const std::string path = room.filePath("goals.txt").toStdString();
   Folder files(room.path().toStdString());
   {
      std::ofstream file(path);
      file << "office: one\nx 2026-10-01 09:15 office: two\n";
   }
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   QCOMPARE(readTasks(path)[1].closed, std::string("2026-10-01 09:15"));
   QCOMPARE(readTasks(path)[1].text, std::string("office: two"));

   QVERIFY(setTaskDone(files, "goals.txt", 1, true, "2026-11-02 14:30"));
   QVERIFY(editTask(files, "goals.txt", 1, "office: one, reworded"));
   QCOMPARE(read(), std::string("x 2026-11-02 14:30 office: one, reworded\nx 2026-10-01 09:15 office: two\n"));

   // A line opened again forgets when it was closed.
   QVERIFY(setTaskDone(files, "goals.txt", 2, false));
   QCOMPARE(read(), std::string("x 2026-11-02 14:30 office: one, reworded\noffice: two\n"));
}

void TimelogTests::aLineKeepsTheTimeItWasWritten()
{
   QTemporaryDir room;
   const std::string path = room.filePath("goals.txt").toStdString();
   Folder files(room.path().toStdString());
   const auto read = [&path]
   {
      std::ifstream file(path);
      std::ostringstream held;
      held << file.rdbuf();
      return held.str();
   };

   QVERIFY(addTask(files, "goals.txt", "office: one", "2026-11-02 09:00"));
   QCOMPARE(readTasks(path)[0].created, std::string("2026-11-02 09:00"));
   QCOMPARE(readTasks(path)[0].text, std::string("office: one"));

   QVERIFY(setTaskDone(files, "goals.txt", 1, true, "2026-11-02 14:30"));
   QCOMPARE(read(), std::string("x 2026-11-02 14:30 2026-11-02 09:00 office: one\n"));
   QCOMPARE(readTasks(path)[0].created, std::string("2026-11-02 09:00"));

   // Opened again, it forgets when it was closed and keeps when it was written.
   QVERIFY(setTaskDone(files, "goals.txt", 1, false));
   QCOMPARE(read(), std::string("2026-11-02 09:00 office: one\n"));
}

void TimelogTests::theSourceChosenOnceIsReadBackNextTime()
{
   QTemporaryDir room;
   const std::string path = room.filePath("timelog/config.toml").toStdString();

   QVERIFY(readSource(path).server.empty());
   QVERIFY(writeSource(path, { "192.168.1.10", "" }));
   QCOMPARE(readSource(path).server, std::string("192.168.1.10"));
   QVERIFY(readSource(path).directory.empty());

   QVERIFY(writeSource(path, { "", "/home/me/logs" }));
   QCOMPARE(readSource(path).directory, std::string("/home/me/logs"));
   QVERIFY(readSource(path).server.empty());
}

void TimelogTests::aFolderIsSyncedUnlessTheSourceSaysNot()
{
   QTemporaryDir room;
   const std::string path = room.filePath("timelog/config.toml").toStdString();

   // A file written before there was a choice says nothing, and the folder is synced.
   QVERIFY(writeSource(path, { "", "/home/me/logs" }));
   std::ofstream(path, std::ios::trunc) << "directory = \"/home/me/logs\"\n";
   QVERIFY(readSource(path).sync);

   QVERIFY(writeSource(path, { "", "/home/me/logs", false }));
   QVERIFY(!readSource(path).sync);
   QCOMPARE(readSource(path).directory, std::string("/home/me/logs"));

   QVERIFY(writeSource(path, { "", "/home/me/logs", true }));
   QVERIFY(readSource(path).sync);
}

namespace
{

// Runs git in the directory as a person who set the upstream up by hand, and hands back what it
// printed.
QString git(const QString &directory, const QStringList &arguments)
{
   QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
   environment.insert("GIT_AUTHOR_NAME", "someone");
   environment.insert("GIT_AUTHOR_EMAIL", "someone@example.org");
   environment.insert("GIT_COMMITTER_NAME", "someone");
   environment.insert("GIT_COMMITTER_EMAIL", "someone@example.org");
   QProcess process;
   process.setProcessEnvironment(environment);
   process.setWorkingDirectory(directory);
   process.setProcessChannelMode(QProcess::MergedChannels);
   process.start("git", arguments);
   process.waitForFinished();
   return QString::fromLocal8Bit(process.readAll());
}

// An upstream holding a log of one line, and two machines that each cloned it.
void shareALog(const QTemporaryDir &room)
{
   git(room.path(), { "init", "-q", "--bare", "-b", "main", "upstream.git" });
   git(room.path(), { "clone", "-q", "upstream.git", "first" });
   std::ofstream(room.filePath("first/log.txt").toStdString()) << "2026-11-09 09:00 arrived\n";
   git(room.filePath("first"), { "add", "log.txt" });
   git(room.filePath("first"), { "commit", "-q", "-m", "a log" });
   git(room.filePath("first"), { "push", "-q", "origin", "main" });
   git(room.path(), { "clone", "-q", "upstream.git", "second" });
}

}  // namespace

void TimelogTests::aLineWrittenOnOneMachineReachesTheOther()
{
   QTemporaryDir room;
   shareALog(room);
   QVERIFY(Repository::isCheckout(room.filePath("first")));

   Repository first(room.filePath("first"));
   first.start();
   QVERIFY(first.write("log.txt", "2026-11-09 09:00 arrived\n2026-11-09 10:00 office: review\n"));
   QTRY_VERIFY_WITH_TIMEOUT(git(room.filePath("upstream.git"), { "show", "main:log.txt" }).contains("office: review"), 10000);
   QVERIFY(first.trouble().isEmpty());

   Repository second(room.filePath("second"));
   QSignalSpy taken(&second, &Repository::changed);
   second.start();
   QTRY_COMPARE_WITH_TIMEOUT(taken.count(), 1, 10000);
   QVERIFY(second.read("log.txt")->find("office: review") != std::string::npos);
}

void TimelogTests::linesAddedOnTwoMachinesAtOnceAreBothKept()
{
   QTemporaryDir room;
   shareALog(room);

   // Both machines add a line to the end of the log, and the first of them pushes it.
   std::ofstream(room.filePath("first/log.txt").toStdString(), std::ios::app) << "2026-11-09 10:00 office: review\n";
   git(room.filePath("first"), { "commit", "-q", "-am", "first" });
   git(room.filePath("first"), { "push", "-q" });
   std::ofstream(room.filePath("second/log.txt").toStdString(), std::ios::app) << "2026-11-09 10:05 upkeep: food\n";
   git(room.filePath("second"), { "commit", "-q", "-am", "second" });

   Repository second(room.filePath("second"));
   second.start();
   QTRY_VERIFY_WITH_TIMEOUT(git(room.filePath("upstream.git"), { "show", "main:log.txt" }).contains("upkeep: food"), 10000);
   const QString shared = git(room.filePath("upstream.git"), { "show", "main:log.txt" });
   QVERIFY(shared.contains("office: review"));
   QVERIFY(second.trouble().isEmpty());
}

void TimelogTests::aMachineWithoutGitSaysSo()
{
   QTemporaryDir room;
   shareALog(room);

   const QByteArray path = qgetenv("PATH");
   qputenv("PATH", room.path().toLocal8Bit());
   Repository first(room.filePath("first"));
   first.start();
   QTRY_VERIFY_WITH_TIMEOUT(first.trouble().contains("cannot run git"), 5000);
   qputenv("PATH", path);
   QVERIFY(!first.online());
}

void TimelogTests::aFolderClosedDuringARoundLetsTheRoundEnd()
{
   QTemporaryDir room;
   shareALog(room);
   QTest::failOnWarning(QRegularExpression("Destroyed while process"));

   // The folder closes while the first round of keeping in step is still running git, with a
   // line written that the round has not yet taken.
   {
      Repository first(room.filePath("first"));
      first.start();
      QVERIFY(first.write("log.txt", "2026-11-09 09:00 arrived\n2026-11-09 10:00 office: review\n"));
   }

   // The line is committed before the folder goes, and the checkout is left clean.
   QVERIFY(git(room.filePath("first"), { "show", "HEAD:log.txt" }).contains("office: review"));
   QCOMPARE(git(room.filePath("first"), { "status", "--porcelain" }).trimmed(), QString());
}

// A guiless main rather than an appless one, because the wire cases need an event loop to run
// their requests in. It still needs no display of any kind.
QTEST_GUILESS_MAIN(TimelogTests)
#include "main.moc"
