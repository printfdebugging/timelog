// The core measured without a display. Every case here reads the fixture log under
// tests/fixtures, or a short log written inline where the case needs a shape the fixture does not
// have.

#include <QtTest>

#include <QDir>
#include <QTemporaryDir>

#include <string>
#include <vector>

#include "timelog/calendar.hpp"
#include "timelog/civil.hpp"
#include "timelog/config.hpp"
#include "timelog/day.hpp"
#include "timelog/log.hpp"
#include "timelog/report.hpp"
#include "timelog/store.hpp"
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

std::vector<Entry> entriesOn(const std::vector<Entry> &entries, const std::string &date)
{
   std::vector<Entry> held;
   for (const auto &entry : entries)
      if (entry.date == date) held.push_back(entry);
   return held;
}

// A directory holding a copy of the fixture, so a case that writes does not touch the one under
// version control.
bool layOut(const QTemporaryDir &room)
{
   for (const char *name : {"config.toml", "log.txt", "tasks.txt"})
   {
      const QString from = QString(TIMELOG_FIXTURES) + "/" + name;
      const QString to = room.filePath(name);
      if (!QFile::copy(from, to)) return false;
   }
   return true;
}

// A configuration with three boxes and nothing else, for the cases that want a shape of their own.
Config plainConfig()
{
   Config held;
   held.groups["sleep"] = Group{"sleep", "Sleep", {"sleep"}};
   held.groups["office"] = Group{"office", "Office", {"office"}};
   held.groups["reading"] = Group{"reading", "Reading", {"reading"}};

   Box sleep;
   sleep.group = "sleep";
   sleep.hours = 8;
   Box office;
   office.group = "office";
   office.hours = 2;
   Box reading;
   reading.group = "reading";
   reading.hours = 1;

   held.boxes = {sleep, office, reading};
   held.natural = {"upkeep"};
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

   void theTotalsRestOnThePrefixRule();
   void aBoxWithNothingLoggedHasNotStarted();
   void aBoxWithSomeOfItsTimeIsRunning();
   void aBoxWithAllOfItsTimeIsDone();
   void theDayNamesTheBoxThatHoldsItAndTheOneThatComesNext();

   void aBoxOutOfOrderIsStillTheBoxThatIsHappening();
   void whatNoBoxAsksForWearsTheCross();
   void whatTheDayCountsAsNaturalIsNotMarkedAndCountsTowardsNothing();

   void whatIsStillToComeIsLaidEndToEndFromNow();
   void aPinnedMeetingSplitsTheBoxItFallsInside();
   void aPinnedMeetingAfterEverythingStillShows();

   void aBoxNamesItselfAtItsFirstEntry();
   void aBoxCloseItsBracketOnItsLastEntry();

   void theMonthGridJudgesEachHourByWhatCoveredMostOfIt();
   void theMonthStopsAtToday();
   void theMonthSaysWhatEachBoxHadAgainstWhatItOwed();
   void theYearLeavesTheDaysAfterTodayOut();

   void theReportStripsTheCategoryAndSortsLongestFirst();

   void writingAnEntryPutsItOnTheEndOfTheLog();
   void editingAnEntryLeavesItsStampAlone();
   void removingAnEntryGivesItsTimeToTheOneAfterIt();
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

void TimelogTests::theTotalsRestOnThePrefixRule()
{
   // The seventy-five minutes under "officework" on the twenty-fifth belong to no box at all.
   const DayState day = readDay(fixtureConfig(), fixtureEntries(), "2026-09-25");
   QCOMPARE(static_cast<int> (day.loose.size()), 3);
   QCOMPARE(day.boxes[2].label, std::string("Office"));
   QCOMPARE(day.boxes[2].logged, 565);
}

void TimelogTests::aBoxWithNothingLoggedHasNotStarted()
{
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: sleep\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n");

   const DayState day = readDay(plainConfig(), entries, "2026-09-25");
   QCOMPARE(day.boxes[2].label, std::string("Reading"));
   QCOMPARE(day.boxes[2].logged, 0);
   QVERIFY(day.boxes[2].status == BoxStatus::NotStarted);
}

void TimelogTests::aBoxWithSomeOfItsTimeIsRunning()
{
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: sleep\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n");

   const DayState day = readDay(plainConfig(), entries, "2026-09-25");
   QCOMPARE(day.boxes[1].label, std::string("Office"));
   QCOMPARE(day.boxes[1].logged, 60);
   QCOMPARE(day.boxes[1].wants, 120);
   QVERIFY(day.boxes[1].status == BoxStatus::Running);
}

void TimelogTests::aBoxWithAllOfItsTimeIsDone()
{
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: sleep\n"
      "2026-09-25 11:00 +0530: office: cool: the tile cache\n");

   const DayState day = readDay(plainConfig(), entries, "2026-09-25");
   QCOMPARE(day.boxes[1].logged, 180);
   QVERIFY(day.boxes[1].status == BoxStatus::Done);

   // A box that has had more than its time is still done, and the day owes nothing for it.
   QCOMPARE(day.owed, 480 + 60);
}

void TimelogTests::theDayNamesTheBoxThatHoldsItAndTheOneThatComesNext()
{
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: sleep\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n");

   const DayState day = readDay(plainConfig(), entries, "2026-09-25");
   QVERIFY(day.running.has_value());
   QCOMPARE(*day.running, 1);
   QVERIFY(day.next.has_value());
   // Sleep owes time too, and it comes first in the order.
   QCOMPARE(*day.next, 0);
}

void TimelogTests::aBoxOutOfOrderIsStillTheBoxThatIsHappening()
{
   // Office written in the middle of the night is office all the same. The order says what is
   // left to do, not what was allowed to happen, so nothing here is marked wrong.
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 01:00 +0530: sleep\n"
      "2026-09-25 02:00 +0530: office: cool: the tile cache\n"
      "2026-09-25 03:00 +0530: sleep\n");

   const std::map<int, bool> verdicts = judge(plainConfig(), entries, "2026-09-25");
   QCOMPARE(verdicts.at(2), true);
   QCOMPARE(verdicts.at(3), true);
}

void TimelogTests::whatNoBoxAsksForWearsTheCross()
{
   // Streaming is not a box of this day, so it is drawn inside whatever it interrupted and marked.
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 01:00 +0530: sleep\n"
      "2026-09-25 02:00 +0530: wasted: streaming: a video\n");

   const std::map<int, bool> verdicts = judge(plainConfig(), entries, "2026-09-25");
   QCOMPARE(verdicts.at(2), false);
}

void TimelogTests::whatTheDayCountsAsNaturalIsNotMarkedAndCountsTowardsNothing()
{
   Config config = plainConfig();
   // Sleep is taken out so that office is the box in hand from the start.
   config.boxes.erase(config.boxes.begin());

   // The first line of a log closes nothing, so the hour of office is the second line.
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: office: cool: sitting down\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n"
      "2026-09-25 09:30 +0530: upkeep: food: lunch\n"
      "2026-09-25 10:00 +0530: health: a walk\n");

   const std::map<int, bool> verdicts = judge(config, entries, "2026-09-25");
   QCOMPARE(verdicts.at(2), true);
   // The lunch is allowed, so it carries no verdict at all.
   QCOMPARE(verdicts.count(3), size_t(0));
   // The walk is not on the list, so it is marked wrong.
   QCOMPARE(verdicts.at(4), false);

   // The half hour of lunch went by inside the box and did not count towards it.
   const DayState day = readDay(config, entries, "2026-09-25");
   QCOMPARE(day.boxes[0].logged, 60);
}

void TimelogTests::whatIsStillToComeIsLaidEndToEndFromNow()
{
   Config config = plainConfig();
   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: sleep\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n");

   // Nine in the morning, with one hour of office and the whole hour of reading still owed. The
   // first box is the anchor the rest of the day follows, so sleep is not laid out again.
   const std::vector<AheadRow> rest = ahead(config, entries, {}, "2026-09-25", 9 * 60);

   QCOMPARE(static_cast<int> (rest.size()), 2);
   QCOMPARE(rest[0].label, std::string("Office"));
   QCOMPARE(rest[0].at, 9 * 60);
   QCOMPARE(rest[0].minutes, 60);
   QCOMPARE(rest[1].label, std::string("Reading"));
   QCOMPARE(rest[1].at, 10 * 60);
   QCOMPARE(rest[1].minutes, 60);
}

void TimelogTests::aPinnedMeetingSplitsTheBoxItFallsInside()
{
   Config config = plainConfig();
   const std::vector<Entry> entries = parseEntries("2026-09-25 08:00 +0530: sleep\n");
   const std::vector<Task> tasks =
      parseTasks("- [ ] office: cool | weekly meeting (:every \"fri\" :at \"10:00\")\n");

   // Nine in the morning with two hours of office owed. The meeting at ten falls inside them.
   const std::vector<AheadRow> rest = ahead(config, entries, tasks, "2026-09-25", 9 * 60);

   QCOMPARE(static_cast<int> (rest.size()), 4);

   QCOMPARE(rest[0].label, std::string("Office"));
   QCOMPARE(rest[0].at, 9 * 60);
   QCOMPARE(rest[0].minutes, 60);

   QVERIFY(rest[1].pinned);
   QCOMPARE(rest[1].label, std::string("weekly meeting"));
   QCOMPARE(rest[1].at, 10 * 60);

   // The hour of office the meeting displaced is laid out again after it.
   QCOMPARE(rest[2].label, std::string("Office"));
   QCOMPARE(rest[2].at, 10 * 60);
   QCOMPARE(rest[2].minutes, 60);
   QVERIFY(!rest[2].pinned);

   QCOMPARE(rest[3].label, std::string("Reading"));
   QCOMPARE(rest[3].at, 11 * 60);
   QCOMPARE(rest[3].minutes, 60);
}

void TimelogTests::aPinnedMeetingAfterEverythingStillShows()
{
   Config config = plainConfig();
   const std::vector<Entry> entries = parseEntries("2026-09-25 08:00 +0530: sleep\n");
   const std::vector<Task> tasks =
      parseTasks("- [ ] office: cool | evening call (:every \"fri\" :at \"20:00\")\n");

   const std::vector<AheadRow> rest = ahead(config, entries, tasks, "2026-09-25", 9 * 60);

   QCOMPARE(static_cast<int> (rest.size()), 3);
   QVERIFY(!rest[0].pinned);
   QVERIFY(!rest[1].pinned);
   QVERIFY(rest[2].pinned);
   QCOMPARE(rest[2].label, std::string("evening call"));
   QCOMPARE(rest[2].at, 20 * 60);
}

void TimelogTests::aBoxNamesItselfAtItsFirstEntry()
{
   const std::vector<TimelineRow> rows = timeline(fixtureConfig(), fixtureEntries(), "2026-09-25");
   QVERIFY(!rows.empty());

   // The first line of the day is the box the first entry belongs to, and the entry stands under
   // it rather than beside it.
   QVERIFY(rows[0].kind == TimelineRow::Kind::Box);
   QCOMPARE(rows[0].label, std::string("Sleep"));
   QVERIFY(rows[0].opens);
   QVERIFY(rows[1].kind == TimelineRow::Kind::LogEntry);
   QCOMPARE(rows[1].text, std::string("sleep"));
   QCOMPARE(rows[1].endMinute, 7 * 60 + 30);

   // A box names itself once, however many of its entries the day holds.
   int named = 0;
   for (const auto &row : rows)
      if (row.kind == TimelineRow::Kind::Box && row.label == "Office") named += 1;
   QCOMPARE(named, 1);

   // Every box of the configuration reaches the page, whether it was written against or not.
   int boxes = 0;
   for (const auto &row : rows)
      if (row.kind == TimelineRow::Kind::Box) boxes += 1;
   QCOMPARE(boxes, 5);

   // The entries are in the order they were stamped in, which is not the order of the boxes.
   int last = -1;
   for (const auto &row : rows)
   {
      if (row.kind != TimelineRow::Kind::LogEntry) continue;
      QVERIFY(row.endMinute >= last);
      last = row.endMinute;
   }
}

void TimelogTests::aBoxCloseItsBracketOnItsLastEntry()
{
   // Two hours of office, then an hour of something else. The box has had its time, so the
   // foreign entry closes the bracket rather than standing inside it.
   Config config = plainConfig();
   config.boxes.erase(config.boxes.begin());

   const std::vector<Entry> entries = parseEntries(
      "2026-09-25 08:00 +0530: office: cool: sitting down\n"
      "2026-09-25 09:00 +0530: office: cool: the tile cache\n"
      "2026-09-25 10:00 +0530: office: cool: the comments\n"
      "2026-09-25 11:00 +0530: errand: the post office\n");

   const std::vector<TimelineRow> rows = timeline(config, entries, "2026-09-25");

   QVERIFY(rows[0].kind == TimelineRow::Kind::Box);
   QCOMPARE(rows[0].label, std::string("Office"));
   QVERIFY(rows[1].edge == TimelineRow::Edge::Open);
   QVERIFY(rows[2].edge == TimelineRow::Edge::Close);
   QCOMPARE(rows[3].text, std::string("errand: the post office"));
   QVERIFY(rows[3].edge == TimelineRow::Edge::None);
   QCOMPARE(static_cast<int> (rows.size()), 5);
}

void TimelogTests::theMonthGridJudgesEachHourByWhatCoveredMostOfIt()
{
   const std::vector<Entry> day = entriesOn(fixtureEntries(), "2026-09-25");
   const std::array<HourCell, 24> hours = hoursOfDay(fixtureConfig(), day);

   // The tenth hour went entirely to "officework", which no box asks for.
   QVERIFY(hours[9] == HourCell::Bad);
   // The fourteenth hour was forty minutes of lunch against twenty of office, so the lunch wins.
   QVERIFY(hours[13] == HourCell::Bad);
   // The eleventh hour was fifteen minutes of "officework" against forty-five of office.
   QVERIFY(hours[10] == HourCell::Good);
   // The ninth hour was five minutes of breakfast against fifty-five of reading.
   QVERIFY(hours[8] == HourCell::Good);

   for (int hour = 0; hour < 24; ++hour)
   {
      if (hour == 9 || hour == 13) continue;
      QVERIFY2(hours[static_cast<size_t> (hour)] == HourCell::Good, qPrintable(QString::number(hour)));
   }

   // A day nothing was written on is blank rather than bad.
   const std::array<HourCell, 24> empty = hoursOfDay(fixtureConfig(), {});
   for (const auto cell : empty) QVERIFY(cell == HourCell::Blank);
}

void TimelogTests::theMonthStopsAtToday()
{
   const MonthGrid grid = monthOf(fixtureConfig(), fixtureEntries(), "2026-09-25", "2026-09-26");
   QCOMPARE(grid.name, std::string("September"));
   QCOMPARE(static_cast<int> (grid.days.size()), 26);
   QCOMPARE(grid.days.front().date, std::string("2026-09-01"));
   QCOMPARE(grid.days.back().date, std::string("2026-09-26"));
   QCOMPARE(grid.days.back().weekday, std::string("Sat"));
}

void TimelogTests::theMonthSaysWhatEachBoxHadAgainstWhatItOwed()
{
   const MonthGrid grid = monthOf(fixtureConfig(), fixtureEntries(), "2026-09-25", "2026-09-26");
   QCOMPARE(static_cast<int> (grid.totals.size()), 5);

   QCOMPARE(grid.totals[2].label, std::string("Office"));
   // Twenty-six days of an eight-hour box, against the seventeen hours and a third that were
   // logged over the twenty-fifth and the twenty-sixth.
   QCOMPARE(grid.totals[2].wants, 480 * 26);
   QCOMPARE(grid.totals[2].done, 565 + 475);

   QCOMPARE(grid.totals[1].label, std::string("Reading"));
   QCOMPARE(grid.totals[1].done, 55 + 125);
}

void TimelogTests::theYearLeavesTheDaysAfterTodayOut()
{
   const YearGrid grid = yearOf(fixtureConfig(), fixtureEntries(), "2026-09-25", "2026-09-26");
   QCOMPARE(grid.year, 2026);
   QCOMPARE(static_cast<int> (grid.months.size()), 12);
   QCOMPARE(static_cast<int> (grid.months[0].days.size()), 31);
   QCOMPARE(static_cast<int> (grid.months[8].days.size()), 26);
   QCOMPARE(static_cast<int> (grid.months[9].days.size()), 0);

   // A day nothing was written on has nothing to say rather than a bad score.
   QVERIFY(!grid.months[8].days[0].share.has_value());
   QVERIFY(grid.months[8].days[24].share.has_value());
   // On the twenty-fifth every box but reading and the editor had its time.
   const double share = *grid.months[8].days[24].share;
   QVERIFY(share > 0.85 && share < 0.95);
}

void TimelogTests::theReportStripsTheCategoryAndSortsLongestFirst()
{
   const Report report =
      buildReport(fixtureConfig(), fixtureEntries(), "office", "2026-09-25", "2026-09-26");

   QCOMPARE(static_cast<int> (report.days.size()), 2);
   QCOMPARE(report.url, std::string("https://example.invalid/timesheet"));

   const ReportDay &first = report.days[0];
   QCOMPARE(first.date, std::string("2026-09-25"));
   QCOMPARE(static_cast<int> (first.lines.size()), 1);
   QCOMPARE(first.lines[0].text, std::string("cool"));
   QCOMPARE(first.lines[0].minutes, 565);
   QCOMPARE(first.body, std::string("9:25 cool"));

   // "officework" never reaches the report, because it is not under office.
   QVERIFY(report.days[1].body.find("officework") == std::string::npos);
}

void TimelogTests::writingAnEntryPutsItOnTheEndOfTheLog()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();
   const int before = static_cast<int> (store.entries().size());

   QVERIFY(store.write("office: cool: the tile cache", "2026-09-27 12:00 +0530"));

   // The line closes what came before it, so the log gains one entry and the day gains its time.
   QCOMPARE(static_cast<int> (store.entries().size()), before + 1);
   const Entry &last = store.entries().back();
   QCOMPARE(last.text, std::string("office: cool: the tile cache"));
   QCOMPARE(last.date, std::string("2026-09-27"));
   QCOMPARE(endedAt(last), 12 * 60);
}

void TimelogTests::editingAnEntryLeavesItsStampAlone()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();

   QVERIFY(store.edit(16, "office: cool: the comment threads"));

   const DayState day = readDay(store.config(), store.entries(), "2026-09-26");
   QCOMPARE(day.boxes[2].lines.front().text, std::string("office: cool: the comment threads"));
   // Only the words changed, so the box still has the minutes it had.
   QCOMPARE(day.boxes[2].logged, 475);
}

void TimelogTests::removingAnEntryGivesItsTimeToTheOneAfterIt()
{
   QTemporaryDir room;
   QVERIFY(layOut(room));

   Store store(room.path().toStdString());
   store.reload();
   const DayState before = readDay(store.config(), store.entries(), "2026-09-26");
   QCOMPARE(before.boxes[1].logged, 125);

   // Line 14 is the hour and five minutes of reading. Taking it out hands that time to the line
   // under it, which is the half hour spent on the plants.
   QVERIFY(store.remove(14));

   const DayState after = readDay(store.config(), store.entries(), "2026-09-26");
   QCOMPARE(after.boxes[1].logged, 60);
   QCOMPARE(static_cast<int> (after.loose.size()), 3);

   int upkeep = 0;
   for (const auto &entry : after.loose)
      if (matches(entry.text, "upkeep: care")) upkeep += entry.minutes;
   QCOMPARE(upkeep, 95);
}

QTEST_APPLESS_MAIN(TimelogTests)
#include "main.moc"
