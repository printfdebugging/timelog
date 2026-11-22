#include "timelog/repository.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSysInfo>

namespace timelog
{

namespace
{

constexpr int syncMilliseconds = 10 * 1000;
constexpr int limitMilliseconds = 60 * 1000;

// The last line git printed, which is where it says what went wrong.
QString lastLine(const QString &output)
{
   const QStringList lines = output.split('\n', Qt::SkipEmptyParts);
   return lines.isEmpty() ? QString() : lines.last().trimmed();
}

}  // namespace

bool Repository::isCheckout(const QString &directory)
{
   return QFileInfo::exists(QDir(directory).filePath(".git"));
}

Repository::Repository(const QString &directory, QObject *parent)
    : QObject(parent)
    , theDirectory(directory)
    , theFolder(directory.toStdString())
    , theEnvironment(QProcessEnvironment::systemEnvironment())
{
   // git asks nothing on a terminal there is none of, and its messages read the same everywhere.
   theEnvironment.insert("GIT_TERMINAL_PROMPT", "0");
   theEnvironment.insert("LC_ALL", "C");

   theGit.setWorkingDirectory(theDirectory);
   theGit.setProcessChannelMode(QProcess::MergedChannels);

   theLimit.setSingleShot(true);
   theLimit.setInterval(limitMilliseconds);
   connect(&theLimit, &QTimer::timeout, &theGit, &QProcess::kill);

   connect(&theGit, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status)
           {
      theLimit.stop();
      const QString output = QString::fromLocal8Bit(theGit.readAll());
      auto then = std::move(theThen);
      theThen = nullptr;
      if (then) then(status == QProcess::NormalExit ? code : -1, output); });
   connect(&theGit, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error)
           {
      if (error != QProcess::FailedToStart) return;
      theLimit.stop();
      theThen = nullptr;
      setOnline(false);
      finish("cannot run git, so " + theDirectory + " is not kept in step: install git and reload"); });

   theClock.setInterval(syncMilliseconds);
   connect(&theClock, &QTimer::timeout, this, &Repository::sync);
}

Repository::~Repository()
{
   theClock.stop();
   // A rebase cut short would leave the checkout half way through, so the round under way is let
   // run to its end. Each command that finishes here starts the next one of the round, up to the
   // last, and a command that runs past the limit ends the wait.
   while (theGit.state() != QProcess::NotRunning && theGit.waitForFinished(limitMilliseconds))
   {
   }
   theThen = nullptr;
   if (theWritten.isEmpty()) return;

   // What was written since the last commit is committed before the window goes, so the next
   // start pushes it.
   QProcess git;
   git.setWorkingDirectory(theDirectory);
   git.setProcessEnvironment(theEnvironment);
   git.start("git", QStringList { "add", "--" } + theWritten);
   if (!git.waitForFinished(limitMilliseconds) || git.exitCode() != 0) return;
   git.start("git", { "commit", "-q", "-m", "timelog on " + QSysInfo::machineHostName() });
   git.waitForFinished(limitMilliseconds);
}

void Repository::start()
{
   theClock.start();
   sync();
}

std::optional<std::string> Repository::read(const std::string &name) const
{
   return theFolder.read(name);
}

bool Repository::write(const std::string &name, const std::string &text)
{
   if (!theFolder.write(name, text)) return false;
   const QString written = QString::fromStdString(name);
   if (!theWritten.contains(written)) theWritten.append(written);
   sync();
   return true;
}

void Repository::run(const QStringList &arguments, std::function<void(int, const QString &)> then)
{
   theThen = std::move(then);
   theGit.setProcessEnvironment(theEnvironment);
   theLimit.start();
   theGit.start("git", arguments);
}

void Repository::sync()
{
   if (theBusy)
   {
      theAgain = true;
      return;
   }
   theBusy = true;
   if (theReady)
      commit();
   else
      prepare();
}

void Repository::prepare()
{
   // Two machines that each added lines to the end of log.txt both keep their lines, rather
   // than stopping at a conflict. The rule is kept in the checkout and is not shared.
   run({ "rev-parse", "--git-path", "info/attributes" }, [this](int code, const QString &output)
       {
      if (code != 0)
      {
         finish(theDirectory + " is not a git checkout: " + lastLine(output));
         return;
      }
      const QString path = QDir(theDirectory).absoluteFilePath(output.trimmed());
      const QString rule = "log.txt merge=union";
      QFile file(path);
      const QString held = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
      file.close();
      if (!held.split('\n').contains(rule))
      {
         QDir().mkpath(QFileInfo(path).absolutePath());
         if (file.open(QIODevice::Append))
            file.write(((held.isEmpty() || held.endsWith('\n') ? "" : "\n") + rule + "\n").toUtf8());
      }

      // A machine that has never been told who commits on it commits as timelog on that machine.
      run({ "config", "user.email" }, [this](int code, const QString &)
          {
         if (code != 0)
         {
            const QString host = QSysInfo::machineHostName();
            theEnvironment.insert("GIT_AUTHOR_NAME", "timelog");
            theEnvironment.insert("GIT_AUTHOR_EMAIL", "timelog@" + host);
            theEnvironment.insert("GIT_COMMITTER_NAME", "timelog");
            theEnvironment.insert("GIT_COMMITTER_EMAIL", "timelog@" + host);
         }
         theReady = true;
         commit(); }); });
}

void Repository::commit()
{
   if (theWritten.isEmpty())
   {
      fetch();
      return;
   }
   const QStringList names = theWritten;
   theWritten.clear();
   run(QStringList { "add", "--" } + names, [this, names](int code, const QString &output)
       {
      if (code != 0)
      {
         theWritten += names;
         finish("cannot commit in " + theDirectory + ": " + lastLine(output));
         return;
      }
      // A file written back as it was leaves nothing to commit, which is not a failure.
      run({ "commit", "-q", "-m", "timelog on " + QSysInfo::machineHostName() }, [this](int code, const QString &output)
          {
         if (code != 0 && !output.contains("nothing to commit") && !output.contains("nothing added to commit"))
         {
            finish("cannot commit in " + theDirectory + ": " + lastLine(output));
            return;
         }
         fetch(); }); });
}

void Repository::fetch()
{
   run({ "rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}" }, [this](int code, const QString &)
       {
      if (code != 0)
      {
         setOnline(false);
         finish("the branch in " + theDirectory + " follows no upstream, so it is shared with nothing");
         return;
      }
      run({ "fetch", "-q" }, [this](int code, const QString &output)
          {
         setOnline(code == 0);
         if (code != 0)
         {
            finish("cannot fetch into " + theDirectory + ": " + lastLine(output));
            return;
         }
         compare(); }); });
}

void Repository::compare()
{
   run({ "rev-list", "--left-right", "--count", "HEAD...@{upstream}" }, [this](int code, const QString &output)
       {
      const QStringList counts = output.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
      if (code != 0 || counts.size() != 2)
      {
         finish("cannot compare " + theDirectory + " with its upstream: " + lastLine(output));
         return;
      }
      theAhead = counts[0].toInt();
      theBehind = counts[1].toInt();
      if (theBehind > 0)
         rebase();
      else
         push(); });
}

void Repository::rebase()
{
   run({ "rebase", "-q", "--autostash", "@{upstream}" }, [this](int code, const QString &output)
       {
      if (code == 0)
      {
         emit changed();
         push();
         return;
      }
      const QString said = lastLine(output);
      run({ "rebase", "--abort" }, [this, said](int, const QString &)
          { finish("this machine and the upstream both changed " + theDirectory + ": settle it with git (" + said + ")"); }); });
}

void Repository::push()
{
   if (theAhead == 0)
   {
      finish(QString());
      return;
   }
   run({ "push", "-q" }, [this](int code, const QString &output)
       { finish(code == 0 ? QString() : "cannot push from " + theDirectory + ": " + lastLine(output)); });
}

void Repository::finish(const QString &trouble)
{
   theBusy = false;
   if (trouble != theTrouble)
   {
      theTrouble = trouble;
      emit stateChanged();
   }
   if (theAgain)
   {
      theAgain = false;
      QTimer::singleShot(0, this, &Repository::sync);
   }
}

void Repository::setOnline(bool online)
{
   if (online == theOnline) return;
   theOnline = online;
   emit stateChanged();
}

}  // namespace timelog
