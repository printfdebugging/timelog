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

#include <string>
#include <vector>

#include "timelog/civil.hpp"
#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/report.hpp"
#include "timelog/store.hpp"
#include "timelog/submitter.hpp"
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
   for (const char *name : { "config.toml", "log.txt", "tasks.txt" })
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

   void aTaskCarriesItsFieldsAndItsCount();
   void aTaskComesRoundOnTheDaysItNames();
   void aChoiceMatchesAnywhereAndTheOpeningOnesComeFirst();
   void anEmptyLineIsCompletedIntoAWholeTask();
   void aChainIsCompletedBetweenTheBoxAndTheBar();
   void aFieldIsCompletedInsideTheBraces();







   void aServerIsNamedForACategory();
   void aValueOpeningWithADollarIsReadFromTheEnvironment();

   void theReportStripsTheCategoryAndSortsLongestFirst();
   void aReportGoesOnTheWireAsAFieldADay();
   void aPeriodWithNothingInItSendsNothing();

   void aReportGoesOverTheWireAsOneForm();
   void aFarEndThatRefusesIsNeverCalledSent();
   void anAddressNothingAnswersOnComesBackAsAnError();
   void aTargetWithNoAddressNeverOpensAConnection();

   void writingAnEntryPutsItOnTheEndOfTheLog();
   void editingAnEntryLeavesItsStampAlone();
   void removingAnEntryGivesItsTimeToTheOneAfterIt();
};

void TimelogTests::theFixtureIsReadable()
{
   QVERIFY(!fixtureConfig().groups.empty());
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
std::vector<std::string> fixtureChains()
{
   return fixtureConfig().chains();
}

std::vector<std::string> choicesAt(const std::string &line, size_t at)
{
   return completeTask(line, at, fixtureChains(), "2026-09-27").choices;
}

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

void TimelogTests::anEmptyLineIsCompletedIntoAWholeTask()
{
   const Completion held = completeTask("", 0, fixtureChains(), "2026-09-27");
   QVERIFY(held.skeleton);
   QCOMPARE(static_cast<int>(held.choices.size()), static_cast<int>(fixtureChains().size()));

   // A choice is the whole shape of a line, so a new task is a keystroke rather than something to
   // remember: the box, a chain and the bar.
   QVERIFY(std::find(held.choices.begin(), held.choices.end(), std::string("- [ ] office: cool | ")) != held.choices.end());

   // A line with only spaces on it is still an empty one, and what is taken replaces them.
   const Completion spaced = completeTask("   ", 3, fixtureChains(), "2026-09-27");
   QVERIFY(spaced.skeleton);
   QCOMPARE(spaced.from, size_t(0));
   QCOMPARE(spaced.length, size_t(3));
}

void TimelogTests::aChainIsCompletedBetweenTheBoxAndTheBar()
{
   // The chains come from the configuration's tasks table, which is where the entry field gets
   // them, and a chain holds a space so the whole of what is typed is what is matched.
   const std::vector<std::string> all = choicesAt("- [ ] ", 6);
   QCOMPARE(all, fixtureChains());

   QCOMPARE(choicesAt("- [ ] off", 9), std::vector<std::string>({ "office: cool" }));
   // And what was typed may sit in the middle of a chain rather than at its start.
   QCOMPARE(choicesAt("- [ ] cool", 10), std::vector<std::string>({ "office: cool" }));
   // In the order the configuration lists them, not sorted behind its back.
   QCOMPARE(choicesAt("- [ ] upkeep: ", 14), std::vector<std::string>({ "upkeep: food", "upkeep: care" }));
   QVERIFY(choicesAt("- [ ] zz", 8).empty());

   // What a choice replaces is the chain as typed, not the box in front of it.
   const Completion held = completeTask("- [ ] off", 9, fixtureChains(), "2026-09-27");
   QCOMPARE(held.from, size_t(6));
   QCOMPARE(held.length, size_t(3));
   QVERIFY(!held.skeleton);

   // Past the bar the words are the person's own.
   QVERIFY(choicesAt("- [ ] office: cool | weekly me", 29).empty());
}

void TimelogTests::aFieldIsCompletedInsideTheBraces()
{
   const std::string line = "- [ ] office: cool | weekly meeting { ";
   const std::vector<std::string> names = { "from", "to", "on", "at", "every", "deadline", "priority" };
   QCOMPARE(choicesAt(line, line.size()), names);
   // Every opens with it and deadline merely holds it, so every comes first.
   QCOMPARE(choicesAt(line + "e", line.size() + 1), std::vector<std::string>({ "every", "deadline" }));

   // After the equals it is the field's own words, and a list of them is still that field.
   const std::string every = line + "every = ";
   QCOMPARE(choicesAt(every, every.size()), std::vector<std::string>({ "\"weekdays\"", "\"weekends\"", "\"everyday\"", "\"mon\"", "\"tue\"", "\"wed\"", "\"thu\"", "\"fri\"", "\"sat\"", "\"sun\"" }));
   QCOMPARE(choicesAt(every + "\"w", every.size() + 2), std::vector<std::string>({ "\"weekdays\"", "\"weekends\"", "\"wed\"" }));
   const std::string listed = every + "{ \"mon\", ";
   QCOMPARE(choicesAt(listed, listed.size()).front(), std::string("\"weekdays\""));

   // A field that wants a date is offered today's, in the form the parser takes.
   const std::string from = line + "from = ";
   QCOMPARE(choicesAt(from, from.size()), std::vector<std::string>({ "\"2026-09-27\"" }));
   QCOMPARE(choicesAt(line + "deadline = ", line.size() + 11), std::vector<std::string>({ "\"2026-09-27\"" }));

   // A comma starts another field rather than another value.
   const std::string after = line + "every = \"thu\", ";
   QCOMPARE(choicesAt(after, after.size()), names);

   // And a field that takes a number or a time of its own is left alone.
   QVERIFY(choicesAt(line + "priority = ", line.size() + 11).empty());
   QVERIFY(choicesAt(line + "at = ", line.size() + 5).empty());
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
   QCOMPARE(static_cast<int>(tasks.size()), 6);

   QCOMPARE(tasks[0].chain, std::string("office: cool"));
   QCOMPARE(tasks[0].text, std::string("weekly meeting"));
   QCOMPARE(static_cast<int>(tasks[0].every.size()), 1);
   QCOMPARE(tasks[0].every[0], std::string("thu"));
   QCOMPARE(tasks[0].at, std::string("14:00"));
   QVERIFY(!tasks[0].done);

   // A list of days is read as a list.
   QCOMPARE(static_cast<int>(tasks[1].every.size()), 3);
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

// A guiless main rather than an appless one, because the wire cases need an event loop to run
// their requests in. It still needs no display of any kind.
QTEST_GUILESS_MAIN(TimelogTests)
#include "main.moc"
