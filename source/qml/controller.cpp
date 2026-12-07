#include "timelog/controller.hpp"

#include "timelog/civil.hpp"
#include "timelog/sheet.hpp"
#include "timelog/source.hpp"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QStandardPaths>
#include <QTimer>

#include <algorithm>

namespace timelog
{

Controller::Controller(QObject *parent)
    : QObject(parent)
    , theStore(std::string())
    , theSheet(std::make_unique<SheetModel>())
    , theSubmission(std::make_unique<Submission>())
    , thePlanner(std::make_unique<Planner>())
{
   QFile taken(QString::fromStdString(takenPath()));
   if (taken.open(QIODevice::ReadOnly | QIODevice::Text))
   {
      for (const QString &line : QString::fromUtf8(taken.readAll()).split('\n'))
         if (!line.trimmed().isEmpty() && !theTaken.contains(line.trimmed())) theTaken.append(line.trimmed());
   }

   // The files of a server are not waited for. The window comes up at once and fills in when
   // they arrive.
   theSource = readSource(sourcePath());
   if (!theSource.server.empty())
      serve(std::make_shared<Mirror>(QString::fromStdString(theSource.server)));
   else
      open(QString::fromStdString(theSource.directory));
   reload();
}

std::string Controller::sourcePath()
{
   return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)).filePath("timelog/config.toml").toStdString();
}

std::string Controller::takenPath()
{
   return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)).filePath("timelog/taken.txt").toStdString();
}

void Controller::open(const QString &directory)
{
   if (theRepository) theRepository->disconnect(this);
   theRepository.reset();
   if (directory.isEmpty() || !theSource.sync || !Repository::isCheckout(directory))
   {
      theStore = Store(directory.toStdString());
      return;
   }
   theRepository = std::make_shared<Repository>(directory);
   theStore = Store(theRepository);
   connect(theRepository.get(), &Repository::changed, this, &Controller::reload);
   connect(theRepository.get(), &Repository::stateChanged, this, &Controller::changed);
   QTimer::singleShot(0, theRepository.get(), &Repository::start);
}

void Controller::serve(std::shared_ptr<Mirror> mirror)
{
   if (theRepository) theRepository->disconnect(this);
   theRepository.reset();
   if (theMirror) theMirror->disconnect(this);
   theMirror = std::move(mirror);
   theMirrorTrouble.clear();
   theStore = Store(theMirror);
   connect(theMirror.get(), &Mirror::changed, this, [this]
           {
      theMirrorTrouble.clear();
      reload(); });
   connect(theMirror.get(), &Mirror::trouble, this, [this](const QString &what)
           {
      theMirrorTrouble = what;
      emit changed(); });
   connect(theMirror.get(), &Mirror::onlineChanged, this, &Controller::changed);
   // Even starting ssh takes a moment, which is left until the window is up.
   QTimer::singleShot(0, theMirror.get(), &Mirror::start);
}

QString Controller::useServer(const QString &address)
{
   if (address.trimmed().isEmpty()) return "type the address of the server";
   const Source source { address.trimmed().toStdString(), std::string() };
   if (!writeSource(sourcePath(), source)) return "cannot write " + QString::fromStdString(sourcePath());
   theSource = source;
   serve(std::make_shared<Mirror>(address));
   reload();
   return QString();
}

QString Controller::useDirectory(const QString &path, bool sync)
{
   const QString directory = QDir::cleanPath(path.trimmed().startsWith("~") ? QDir::homePath() + path.trimmed().mid(1) : path.trimmed());
   if (directory.isEmpty()) return "type the path of the directory";
   if (!QFileInfo(directory).isDir()) return "there is no directory at " + directory;
   const Source source { std::string(), directory.toStdString(), sync };
   if (!writeSource(sourcePath(), source)) return "cannot write " + QString::fromStdString(sourcePath());
   theSource = source;
   if (theMirror) theMirror->disconnect(this);
   theMirror.reset();
   theMirrorTrouble.clear();
   open(directory);
   reload();
   return QString();
}

bool Controller::reachable() const
{
   if (theMirror) return theMirror->online();
   if (theRepository) return theRepository->online();
   return ready() && theStore.error().empty();
}

QString Controller::directory() const
{
   return QString::fromStdString(theStore.where());
}

QString Controller::today() const
{
   return QString::fromStdString(Store::todayString());
}

QString Controller::error() const
{
   if (!ready()) return QString();
   // A copy that cannot be read is most often one the server never filled, so the server's
   // trouble says more.
   if (!theMirrorTrouble.isEmpty()) return theMirrorTrouble;
   if (theRepository && !theRepository->trouble().isEmpty()) return theRepository->trouble();
   // Files still on their way are not yet missing.
   if (loading()) return QString();
   return QString::fromStdString(theStore.error());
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
   thePlanner->setFiles(theStore.files());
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
      thePlanner->setEntries(entries);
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

bool Controller::addTicked(const QString &text)
{
   const QString said = text.trimmed();
   if (said.isEmpty()) return false;
   // The stamps of the log hold no seconds, so how long ago the last tick was is kept here.
   const int recent = theTicked.isValid() && theTicked.elapsed() < 60 * 1000 ? theTickedLine : 0;
   const int line = theStore.writeTicked(said.toStdString(), Store::stampNow(), recent);
   if (line == 0) return false;
   theTickedLine = line;
   theTicked.start();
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
   // The matches keep the order they are handed in, so the list reads in the order of the tags.
   std::sort(choices.begin(), choices.end(), chainBefore);

   QStringList found;
   for (const auto &one : matching(choices, typed.toStdString())) found.append(QString::fromStdString(one));

   QStringList held;
   for (const QString &one : theTaken)
      if (found.contains(one)) held.append(one);
   for (const QString &one : found)
      if (!held.contains(one)) held.append(one);
   return held;
}

void Controller::rememberChain(const QString &chain)
{
   const QString said = chain.trimmed();
   if (said.isEmpty()) return;
   theTaken.removeAll(said);
   theTaken.prepend(said);
   // The list keeps what has been taken lately, which is all that ever comes to the top.
   while (theTaken.size() > 500) theTaken.removeLast();

   const QString path = QString::fromStdString(takenPath());
   QDir().mkpath(QFileInfo(path).absolutePath());
   QFile file(path);
   if (file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) file.write((theTaken.join('\n') + '\n').toUtf8());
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
