// What the interface talks to. It holds the directory, reads it, and hands the views the rows they
// draw. No arithmetic of its own lives here.
//
// The files are those of the directory last chosen in the window, kept in step with its upstream
// where it is a git checkout and syncing was left on, or those of the server last chosen there,
// held in memory.

#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QtQmlIntegration>

#include <memory>

#include "timelog/mirror.hpp"
#include "timelog/planner.hpp"
#include "timelog/repository.hpp"
#include "timelog/sheetmodel.hpp"
#include "timelog/source.hpp"
#include "timelog/submission.hpp"
#include "timelog/store.hpp"

namespace timelog
{

class Controller : public QObject
{
   Q_OBJECT
   QML_ELEMENT

   Q_PROPERTY(QString directory READ directory NOTIFY changed)
   // Whether there are files to read at all, which there are not until a server or a directory has
   // been chosen.
   Q_PROPERTY(bool ready READ ready NOTIFY changed)
   // Whether the files of the server chosen are still on their way, so there is nothing to show yet.
   Q_PROPERTY(bool loading READ loading NOTIFY changed)
   // The server or the directory chosen, one of them empty, and whether it can be read now: the
   // server answered the last request, or the directory holds a configuration that reads.
   Q_PROPERTY(QString server READ server NOTIFY changed)
   Q_PROPERTY(QString chosenDirectory READ chosenDirectory NOTIFY changed)
   // Whether the directory chosen is kept in step with its upstream where it is a git checkout.
   Q_PROPERTY(bool autoSync READ autoSync NOTIFY changed)
   Q_PROPERTY(bool reachable READ reachable NOTIFY changed)
   Q_PROPERTY(QString today READ today NOTIFY changed)
   Q_PROPERTY(QString error READ error NOTIFY changed)
   Q_PROPERTY(QStringList chains READ chains NOTIFY changed)
   Q_PROPERTY(timelog::SheetModel *sheet READ sheet CONSTANT)
   Q_PROPERTY(timelog::Submission *submission READ submission CONSTANT)
   Q_PROPERTY(timelog::Planner *planner READ planner CONSTANT)

   public:
   explicit Controller(QObject *parent = nullptr);

   // The file that keeps the server or the directory chosen, timelog/config.toml in the
   // configuration directory of the user.
   static std::string sourcePath();

   QString directory() const;
   bool ready() const
   {
      return theStore.files() != nullptr;
   }
   bool loading() const
   {
      return theMirror && !theMirror->loaded();
   }
   QString server() const
   {
      return QString::fromStdString(theSource.server);
   }
   QString chosenDirectory() const
   {
      return QString::fromStdString(theSource.directory);
   }
   bool autoSync() const
   {
      return theSource.sync;
   }
   bool reachable() const;
   QString today() const;
   QString error() const;
   QStringList chains() const
   {
      return theChains;
   }

   SheetModel *sheet() const
   {
      return theSheet.get();
   }
   Submission *submission() const
   {
      return theSubmission.get();
   }
   Planner *planner() const
   {
      return thePlanner.get();
   }

   // Reads the three files again and fills the models.
   Q_INVOKABLE void reload();

   // Reads the log from that server, or from that directory, from now on and at every start. A
   // directory that is a git checkout is kept in step with its upstream where sync is true. The
   // answer is empty where it worked, and says what went wrong where it did not, in which case
   // nothing changes.
   Q_INVOKABLE QString useServer(const QString &address);
   Q_INVOKABLE QString useDirectory(const QString &path, bool sync = true);

   // Writes an entry with the time now, which closes whatever was being done since the line above
   // it in the log.
   Q_INVOKABLE bool addEntry(const QString &text);

   // Writes a task that was ticked, stamped now. A task ticked within a minute of the one before,
   // under the same first tag, goes on the end of the line that one went to, after a comma, so
   // tasks ticked together share an entry rather than each measuring nothing.
   Q_INVOKABLE bool addTicked(const QString &text);
   Q_INVOKABLE bool editEntry(int line, const QString &text);

   // Changes the words of the entry on that line, keeping the tag it was filed under. An entry
   // that ran through midnight is two rows of one line, so either of them reaches the same line.
   Q_INVOKABLE bool editDescription(int line, const QString &description);

   // The gap between the last stamp of the log and now, as hours and minutes. It is what an
   // entry saved this moment would be worth.
   Q_INVOKABLE QString sinceText() const;

   // The chains that hold the letters typed, in order. The one list, matched the one way, for the
   // entry field, the task field and the panel alike. It holds the chains the configuration lists
   // and the whole chain of tags of each task. The chains taken before come first, the one taken
   // last at the top, and the rest follow in the order matching gives them.
   Q_INVOKABLE QStringList matchingChains(const QString &typed) const;

   // Notes that a chain was taken from what was offered, so it is offered first from then on.
   Q_INVOKABLE void rememberChain(const QString &chain);

   // The file that keeps the chains taken, the last one first, timelog/taken.txt in the
   // configuration directory of the user.
   static std::string takenPath();

   // The configuration as it stands, and putting it back. Saving answers with an empty string
   // where it took and with what was wrong where it did not.
   Q_INVOKABLE QString configText() const;
   Q_INVOKABLE QString saveConfig(const QString &text);

   // Puts text on the clipboard, which QML has no way of its own to reach.
   Q_INVOKABLE void copy(const QString &text) const;

   signals:
   void changed();

   private:
   // Reread says whether the log itself changed, since only then is the chart gathered again.
   void refill(bool reread);

   // Reads the files of a server from now on. They come after the window is up, and everything
   // is read again when they do.
   void serve(std::shared_ptr<Mirror> mirror);

   // Reads the files of a directory on this machine from now on, through git where it is a
   // checkout.
   void open(const QString &directory);

   // Points the planner at tasks.txt among the files.
   void plan();

   // The files of the server where a server was chosen, and what last went wrong in keeping them
   // in step.
   std::shared_ptr<Mirror> theMirror;
   QString theMirrorTrouble;
   // The checkout where the directory chosen is one.
   std::shared_ptr<Repository> theRepository;
   Source theSource;

   Store theStore;
   QStringList theChains;
   // The chains taken from what was offered, the last one first, each once.
   QStringList theTaken;

   std::unique_ptr<SheetModel> theSheet;
   std::unique_ptr<Submission> theSubmission;
   std::unique_ptr<Planner> thePlanner;
   // The line of log.txt the last ticked task went to, and the time since it was ticked, which is
   // not running until a task has been ticked.
   int theTickedLine = 0;
   QElapsedTimer theTicked;
};

}  // namespace timelog
