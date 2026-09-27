#include "timelog/controller.hpp"

#include "timelog/civil.hpp"
#include "timelog/report.hpp"
#include "timelog/sheet.hpp"

#include <QClipboard>
#include <QGuiApplication>

namespace timelog
{

Controller::Controller(QObject *parent)
    : QObject(parent)
    , theStore(Store::homeFromEnvironment())
    , theSheet(std::make_unique<SheetModel>())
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

   theChains.clear();
   for (const auto &chain : config.chains()) theChains.append(QString::fromStdString(chain));

   // The timesheet and the report read the whole log rather than the day on screen, so they are
   // only gathered again when the log itself has changed.
   if (reread)
   {
      theSheet->setSource(entries, config.chains());
      theReport->setSource(config, entries);
   }

   // The report follows the day on screen, so it is moved on every fill rather than only when the
   // log itself has changed.
   theReport->setDate(date);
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

bool Controller::editDescription(int line, const QString &description)
{
   const std::vector<Entry> &entries = theStore.entries();
   const Entry *held = nullptr;
   for (const auto &one : entries)
      if (one.line == line) held = &one;
   if (held == nullptr) return false;

   std::string tag;
   splitEntry(held->text, theStore.config().chains(), &tag, nullptr);

   const std::string said = description.trimmed().toStdString();
   if (tag.empty()) return editEntry(line, QString::fromStdString(said));
   return editEntry(line, QString::fromStdString(said.empty() ? tag : tag + ": " + said));
}

bool Controller::removeEntry(int line)
{
   if (!theStore.remove(line)) return false;
   refill(true);
   emit changed();
   return true;
}

QString Controller::sinceText() const
{
   return QString::fromStdString(durationText(sinceLast(theStore.entries(), Store::todayString(), Store::minuteNow())));
}

void Controller::stepDay(int by)
{
   setDate(QString::fromStdString(shiftDate(theDate.toStdString(), by)));
}

void Controller::goToday()
{
   setDate(today());
}

QStringList Controller::matchingChains(const QString &typed) const
{
   QStringList held;
   for (const auto &one : matching(theStore.config().chains(), typed.toStdString())) held.append(QString::fromStdString(one));
   return held;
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
