#include "timelog/controller.hpp"

#include "timelog/civil.hpp"
#include "timelog/day.hpp"
#include "timelog/report.hpp"
#include "timelog/tasks.hpp"

#include <QClipboard>
#include <QGuiApplication>

namespace timelog
{

Controller::Controller(QObject *parent)
    : QObject(parent)
    , theStore(Store::homeFromEnvironment())
    , theTimeline(std::make_unique<TimelineModel>())
    , theAhead(std::make_unique<AheadModel>())
    , theWhere(std::make_unique<BreakdownModel>())
    , theChart(std::make_unique<ChartModel>())
    , theReport(std::make_unique<ReportModel>())
{
   theDate = QString::fromStdString(Store::todayString());
   reload();
}

QString Controller::directory() const
{
   return QString::fromStdString(theStore.directory());
}

QString Controller::today() const
{
   return QString::fromStdString(Store::todayString());
}

bool Controller::showingToday() const
{
   return theDate == today();
}

QString Controller::error() const
{
   return QString::fromStdString(theStore.error());
}

void Controller::setDate(const QString &date)
{
   if (date == theDate) return;
   theDate = date;
   refill(false);
   emit changed();
}

void Controller::reload()
{
   theStore.reload();
   refill(true);
   emit changed();
}

void Controller::refill(bool reread)
{
   const Config &config = theStore.config();
   const std::vector<Entry> &entries = theStore.entries();
   const std::string date = theDate.toStdString();
   const std::string today = Store::todayString();

   theTimeline->setRows(::timelog::timeline(config, entries, date));

   // What is still to come belongs to a day that has not finished, so an older day shows none of
   // it.
   if (date == today)
      theAhead->setRows(::timelog::ahead(config, entries, theStore.tasks(), date, Store::minuteNow()));
   else
      theAhead->setRows({});

   const DayState day = readDay(config, entries, date);
   theLoggedText = QString::fromStdString(spanText(day.logged));
   theOwedText = QString::fromStdString(spanText(day.owed));

   theChains.clear();
   for (const auto &chain : config.chains()) theChains.append(QString::fromStdString(chain));

   // The chart reads the whole log rather than the day on screen, so it is only gathered again
   // when the log itself has changed.
   if (reread)
   {
      std::string firstDay;
      std::string lastDay;
      for (const auto &one : entries)
      {
         if (firstDay.empty() || one.date < firstDay) firstDay = one.date;
         if (one.date > lastDay) lastDay = one.date;
      }
      theChart->setSource(entries, firstDay, lastDay);
      theWhere->setSource(entries);
      theReport->setSource(config, entries);
   }

   // The report follows the day on screen, so it is moved on every fill rather than only when the
   // log itself has changed.
   theReport->setDate(date);
   theWhere->setDate(date);
}

bool Controller::addEntry(const QString &text)
{
   const QString said = text.trimmed();
   if (said.isEmpty()) return false;
   if (!theStore.writeNow(said.toStdString())) return false;
   refill(true);
   emit changed();
   return true;
}

bool Controller::editEntry(int line, const QString &text)
{
   const QString said = text.trimmed();
   if (said.isEmpty()) return false;
   if (!theStore.edit(line, said.toStdString())) return false;
   refill(true);
   emit changed();
   return true;
}

bool Controller::removeEntry(int line)
{
   if (!theStore.remove(line)) return false;
   refill(true);
   emit changed();
   return true;
}

void Controller::stepDay(int by)
{
   setDate(QString::fromStdString(shiftDate(theDate.toStdString(), by)));
}

void Controller::goToday()
{
   setDate(today());
}

QString Controller::startOf(int boxIndex) const
{
   const Config &config = theStore.config();
   if (boxIndex < 0 || boxIndex >= static_cast<int>(config.boxes.size())) return QString();
   const std::vector<std::string> &match = config.matchOf(config.boxes[static_cast<size_t>(boxIndex)]);
   if (match.empty()) return QString();
   return QString::fromStdString(match.front() + ": ");
}

QStringList Controller::matchingChains(const QString &typed) const
{
   QStringList held;
   for (const auto &one : matching(theStore.config().chains(), typed.toStdString())) held.append(QString::fromStdString(one));
   return held;
}

QVariantMap Controller::taskCompletion(const QString &line, int at, const QString &config) const
{
   std::vector<std::string> chains = theStore.config().chains();
   if (!config.isEmpty())
   {
      std::string trouble;
      const Config held = parseConfig(config.toStdString(), &trouble);
      if (trouble.empty() && !held.tasks.empty()) chains = held.chains();
   }

   const Completion said = completeTask(line.toStdString(), static_cast<size_t>(std::max(0, at)), chains, Store::todayString());

   QStringList choices;
   for (const auto &one : said.choices) choices.append(QString::fromStdString(one));

   QVariantMap held;
   held["from"] = static_cast<int>(said.from);
   held["length"] = static_cast<int>(said.length);
   held["choices"] = choices;
   held["skeleton"] = said.skeleton;
   return held;
}

QString Controller::fileText(const QString &name) const
{
   return QString::fromStdString(theStore.fileText(name.toStdString()));
}

QString Controller::saveFile(const QString &name, const QString &text)
{
   std::string trouble;
   if (!theStore.writeFile(name.toStdString(), text.toStdString(), &trouble)) return QString::fromStdString(trouble);

   // Everything on every page is worked out from the file, so everything is worked out again.
   refill(true);
   emit changed();
   return QString();
}

QStringList Controller::reportCategories() const
{
   QStringList held;
   for (const auto &target : theStore.config().servers) held.append(QString::fromStdString(target.category));
   return held;
}

void Controller::copy(const QString &text) const
{
   if (QClipboard *board = QGuiApplication::clipboard()) board->setText(text);
}

QString Controller::reportFor(const QString &category) const
{
   int onYear = 0, onMonth = 0, onDay = 0;
   const std::string date = theDate.toStdString();
   splitDate(date, &onYear, &onMonth, &onDay);
   const std::string first = dateString(onYear, onMonth, 1);
   const std::string last = dateString(onYear, onMonth, daysInMonth(onYear, onMonth));

   const Report report = buildReport(theStore.config(), theStore.entries(), category.toStdString(), first, last);
   return QString::fromStdString(reportText(report));
}

}  // namespace timelog
