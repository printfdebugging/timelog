// The core measured without a display. Every case here reads the fixture log under
// tests/fixtures, or a short log written inline where the case needs a shape the fixture does not
// have.

#include <QtTest>

#include <string>
#include <vector>

#include "timelog/civil.hpp"
#include "timelog/config.hpp"
#include "timelog/log.hpp"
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
   static Config held = [] {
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

} // namespace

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

   void aTaskCarriesItsFieldsAndItsCount();
   void aTaskComesRoundOnTheDaysItNames();



};

void TimelogTests::theFixtureIsReadable()
{
   QCOMPARE(static_cast<int> (fixtureConfig().boxes.size()), 5);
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
   QVERIFY(!matchesAny("officework: a name that only looks like office", {"office", "sleep"}));
}

void TimelogTests::anEntryThroughMidnightBecomesTwo()
{
   const std::vector<Entry> entries = parseEntries(
      "2026-09-24 23:10 +0530: editor: roots: text shaping\n"
      "2026-09-25 07:30 +0530: sleep\n");

   QCOMPARE(static_cast<int> (entries.size()), 2);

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
      "2026-09-27 00:00 +0530: reading: book: the mythical man month\n");

   QCOMPARE(static_cast<int> (entries.size()), 1);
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
      "2026-09-26 23:00 +0530: editor: roots: the line cache\n");

   QCOMPARE(static_cast<int> (entries.size()), 1);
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
      "2026-09-25 21:00 +0530: office: cool: review round ** interrupted\n");

   QCOMPARE(static_cast<int> (entries.size()), 1);
   QVERIFY(entries[0].slack);
   QCOMPARE(entries[0].minutes, 150);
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

void TimelogTests::aTaskCarriesItsFieldsAndItsCount()
{
   const std::vector<Task> tasks = readTasks(fixture("tasks.txt"));
   QCOMPARE(static_cast<int> (tasks.size()), 6);

   QCOMPARE(tasks[0].chain, std::string("office: cool"));
   QCOMPARE(tasks[0].text, std::string("weekly meeting"));
   QCOMPARE(static_cast<int> (tasks[0].every.size()), 1);
   QCOMPARE(tasks[0].every[0], std::string("thu"));
   QCOMPARE(tasks[0].at, std::string("14:00"));
   QVERIFY(!tasks[0].done);

   // A list of days is read as a list.
   QCOMPARE(static_cast<int> (tasks[1].every.size()), 3);
   QCOMPARE(tasks[1].every[2], std::string("fri"));

   // A task that comes round is never crossed off: its box counts the times it has been kept.
   QCOMPARE(tasks[2].kept, 3);
   QVERIFY(!tasks[2].done);

   // A one-off that has been kept carries the day and time it was kept on.
   QVERIFY(tasks[3].done);
   QCOMPARE(tasks[3].stamp, std::string("2026-09-26 11:07"));
   QCOMPARE(tasks[3].chain, std::string("upkeep: food"));
   QCOMPARE(tasks[3].text, std::string("breakfast"));

   QCOMPARE(tasks[4].deadline, std::string("2026-10-01"));
   QCOMPARE(tasks[4].priority, std::string("2"));
}

void TimelogTests::aTaskComesRoundOnTheDaysItNames()
{
   const std::vector<Task> tasks = readTasks(fixture("tasks.txt"));

   // The twenty-fourth of September 2026 is a Thursday and the twenty-fifth a Friday.
   QCOMPARE(weekdayOf("2026-09-24"), 4);
   QCOMPARE(weekdayOf("2026-09-25"), 5);

   QVERIFY(taskOnDay(tasks[0], "2026-09-24"));
   QVERIFY(!taskOnDay(tasks[0], "2026-09-25"));

   QVERIFY(taskOnDay(tasks[1], "2026-09-25"));
   QVERIFY(!taskOnDay(tasks[1], "2026-09-24"));

   QVERIFY(taskOnDay(tasks[2], "2026-09-24"));
   QVERIFY(taskOnDay(tasks[2], "2026-09-25"));

   // From and to bound a task in time.
   QVERIFY(taskOnDay(tasks[5], "2026-09-25"));
   QVERIFY(!taskOnDay(tasks[5], "2026-08-31"));
   QVERIFY(!taskOnDay(tasks[5], "2026-10-01"));
}

QTEST_APPLESS_MAIN(TimelogTests)
#include "main.moc"
