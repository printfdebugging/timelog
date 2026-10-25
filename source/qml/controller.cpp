#include "timelog/controller.hpp"

#include "timelog/civil.hpp"
#include "timelog/sheet.hpp"

#include <QClipboard>
#include <QGuiApplication>

#include <algorithm>

namespace timelog
{

Controller::Controller(QObject *parent)
    : QObject(parent)
    , theMirror(Mirror::fromEnvironment())
    , theStore(theMirror ? theMirror->directory().toStdString() : Store::homeFromEnvironment())
    , theSheet(std::make_unique<SheetModel>())
    , theSubmission(std::make_unique<Submission>())
    , thePlanner(std::make_unique<Planner>())
{
   if (theMirror)
   {
      theMirrorTrouble = theMirror->pull();
      connect(theMirror.get(), &Mirror::changed, this, [this]
              {
         theMirrorTrouble.clear();
         reload(); });
      connect(theMirror.get(), &Mirror::trouble, this, [this](const QString &what)
              {
         theMirrorTrouble = what;
         emit changed(); });
      theMirror->start();
   }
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

QString Controller::error() const
{
   if (!theStore.error().empty()) return QString::fromStdString(theStore.error());
   return theMirrorTrouble;
}

void Controller::reload()
{
   theStore.reload();
   refill(true);
   plan();
   emit changed();
}

void Controller::plan()
{
   std::vector<std::string> calendars = theStore.config().calendars;
   if (calendars.empty()) calendars.push_back(theStore.pathOf("calendar.ics"));
   thePlanner->setFiles(calendars, theStore.pathOf("tasks.txt"));
}

void Controller::refill(bool reread)
{
   const Config &config = theStore.config();
   const std::vector<Entry> &entries = theStore.entries();

   theChains.clear();
   for (const auto &chain : config.chains()) theChains.append(QString::fromStdString(chain));

   // Everything here reads the whole log rather than one day of it, so it is gathered again only
   // when the log itself has changed.
   if (reread)
   {
      theSheet->setSource(entries, config.chains());
      theSubmission->setSource(config, entries);
   }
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

QString Controller::sinceText() const
{
   return QString::fromStdString(durationText(sinceLast(theStore.entries(), Store::todayString(), Store::minuteNow())));
}

QStringList Controller::matchingChains(const QString &typed) const
{
   std::vector<std::string> choices = theStore.config().chains();
   for (const auto &one : thePlanner->chains())
      if (std::find(choices.begin(), choices.end(), one) == choices.end()) choices.push_back(one);

   QStringList held;
   for (const auto &one : matching(choices, typed.toStdString())) held.append(QString::fromStdString(one));
   return held;
}

QString Controller::configText() const
{
   return QString::fromStdString(theStore.configText());
}

QString Controller::saveConfig(const QString &text)
{
   std::string trouble;
   if (!theStore.writeConfig(text.toStdString(), &trouble)) return QString::fromStdString(trouble);

   // Everything on the page is worked out from the file, so everything is worked out again.
   refill(true);
   plan();
   emit changed();
   return QString();
}

void Controller::copy(const QString &text) const
{
   if (QClipboard *board = QGuiApplication::clipboard()) board->setText(text);
}

}  // namespace timelog
