// How long each step from the text of a log to the stats table takes on ten years of it. These
// are measurements to compare before and after a change, and nothing here fails on a time. They
// mean something only in a release build, so make bench runs them there.

#include <QTest>

#include "../generated.hpp"
#include "timelog/civil.hpp"
#include "timelog/log.hpp"
#include "timelog/sheet.hpp"
#include "timelog/sheetmodel.hpp"
#include "timelog/store.hpp"

using namespace timelog;

class TimelogBench : public QObject
{
   Q_OBJECT

   private slots:
   void initTestCase();

   void readingTheLog();
   void layingOutTheWeeks();
   void countingTheCategoriesOfTheYear();
   void fillingTheStatsTable();

   private:
   std::string theText;
   std::vector<std::string> theTags;
   std::vector<Entry> theEntries;
   std::vector<SheetWeek> theWeeks;
   std::vector<std::string> theMondays;
};

void TimelogBench::initTestCase()
{
   const std::string today = Store::todayString();
   int year = 0, month = 0, day = 0;
   splitDate(today, &year, &month, &day);

   theText = generated::log(10, today);
   theTags = generated::tags();
   theEntries = parseEntries(theText);
   theWeeks = sheetOf(theEntries, theTags);
   theMondays = weeksOfYear(year);
   // The first entry of each day runs from the evening before, through midnight, so it is two.
   QVERIFY(theEntries.size() >= 10 * 365 * 12);
}

void TimelogBench::readingTheLog()
{
   QBENCHMARK
   {
      const std::vector<Entry> entries = parseEntries(theText);
      QVERIFY(!entries.empty());
   }
}

void TimelogBench::layingOutTheWeeks()
{
   QBENCHMARK
   {
      const std::vector<SheetWeek> weeks = sheetOf(theEntries, theTags);
      QVERIFY(!weeks.empty());
   }
}

void TimelogBench::countingTheCategoriesOfTheYear()
{
   QBENCHMARK
   {
      const std::vector<TagWeeks> rows = tagWeeks(theWeeks, theTags, theMondays);
      QCOMPARE(static_cast<int>(rows.size()), 8);
   }
}

void TimelogBench::fillingTheStatsTable()
{
   SheetModel model;
   model.setSource(theEntries, theTags);
   QBENCHMARK
   {
      const QVariantMap table = model.tagsByWeek();
      QCOMPARE(table["rows"].toList().size(), 8);
   }
}

QTEST_GUILESS_MAIN(TimelogBench)
#include "main.moc"
