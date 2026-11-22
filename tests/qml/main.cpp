// The pages of the window, run against logs of their own. Each case writes the files it needs into
// a directory of its own with the fixture below, and the controller it makes then reads them, the
// way the window reads the directory chosen in it. The cases in tests/qml run by default, and the
// timings in tests/bench run when that directory is given with -input.
//
// The configuration directory of the user is a temporary one for the whole run, so the directory
// a case chooses is never the one the window on this machine reads.

#include <QDir>
#include <QFile>
#include <QObject>
#include <QProcess>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtQuickTest>

#include "../generated.hpp"
#include "timelog/civil.hpp"
#include "timelog/sheet.hpp"
#include "timelog/source.hpp"
#include "timelog/store.hpp"

namespace
{

class Fixture : public QObject
{
   Q_OBJECT

   public:
   explicit Fixture(QObject *parent = nullptr)
       : QObject(parent)
   {
      qputenv("XDG_CONFIG_HOME", theRoom.filePath("config").toLocal8Bit());
   }

   // Makes a new directory holding the three files and chooses it as the log, and hands back its
   // path. A controller made after this reads it.
   Q_INVOKABLE QString start(const QString &config, const QString &log, const QString &tasks)
   {
      const QString directory = theRoom.filePath(QString("log%1").arg(++theCount));
      QDir().mkpath(directory);
      write(directory + "/config.toml", config);
      write(directory + "/log.txt", log);
      write(directory + "/tasks.txt", tasks);
      timelog::writeSource(sourcePath().toStdString(), { std::string(), directory.toStdString() });
      return directory;
   }

   // The Monday of a week of the year the stats page shows that has begun, as "2026-11-16". It is
   // the week of today, or the first week of the year where today falls before it.
   Q_INVOKABLE QString monday() const
   {
      const std::string today = timelog::Store::todayString();
      int year = 0, month = 0, day = 0;
      timelog::splitDate(today, &year, &month, &day);
      const std::vector<std::string> mondays = timelog::weeksOfYear(year);
      std::string found = mondays.front();
      for (const auto &one : mondays)
         if (one <= today) found = one;
      return QString::fromStdString(found);
   }

   // The day that many days after the date given, as "2026-11-17".
   Q_INVOKABLE QString shift(const QString &date, int days) const
   {
      return QString::fromStdString(timelog::shiftDate(date.toStdString(), days));
   }

   // The configuration of the generated log, and that many years of the log up to today.
   Q_INVOKABLE QString generatedConfig() const
   {
      return QString::fromStdString(timelog::generated::config());
   }
   Q_INVOKABLE QString generatedLog(int years) const
   {
      return QString::fromStdString(timelog::generated::log(years, timelog::Store::todayString()));
   }

   // The whole of a file, and empty where there is none.
   Q_INVOKABLE QString read(const QString &path) const
   {
      QFile file(path);
      return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
   }

   // The file that keeps the source chosen.
   Q_INVOKABLE QString sourcePath() const
   {
      return theRoom.filePath("config/timelog/config.toml");
   }

   // Runs git in the directory as someone who set it up by hand, and hands back what it printed.
   Q_INVOKABLE QString git(const QString &directory, const QStringList &arguments) const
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

   private:
   static void write(const QString &path, const QString &text)
   {
      QFile file(path);
      if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) file.write(text.toUtf8());
   }

   QTemporaryDir theRoom;
   int theCount = 0;
};

class Setup : public QObject
{
   Q_OBJECT

   public slots:
   void qmlEngineAvailable(QQmlEngine *engine)
   {
      engine->rootContext()->setContextProperty("fixture", new Fixture(engine));
   }
};

}  // namespace

QUICK_TEST_MAIN_WITH_SETUP(timelog, Setup)
#include "main.moc"
