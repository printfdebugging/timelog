// The files of a directory on this machine that is a git checkout, kept in step with the upstream
// its branch follows, which other machines push to as well.
//
// A file written here is committed, and the commit is pushed. Every ten seconds the upstream is
// fetched, and what it holds that the checkout does not is rebased under the commits made here.
// Nothing here waits on git: each command runs in a process of its own while the window goes on,
// one command at a time.
//
// log.txt only ever gains lines at its end, so lines that two machines added at the same time are
// both kept. Any other file changed on both sides is left for the user to settle with git, and the
// checkout stays as it was until then.

#pragma once

#include <QObject>
#include <QProcess>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>
#include <QTimer>

#include <functional>

#include "timelog/files.hpp"

namespace timelog
{

class Repository : public QObject, public Files
{
   Q_OBJECT

   public:
   // Whether the directory is the top of a git checkout.
   static bool isCheckout(const QString &directory);

   explicit Repository(const QString &directory, QObject *parent = nullptr);
   ~Repository() override;

   // Takes in what the upstream holds now, and from then on every ten seconds.
   void start();

   // Whether the last round of keeping in step reached the upstream.
   bool online() const
   {
      return theOnline;
   }

   // What went wrong in the last round of keeping in step, and empty where nothing did.
   QString trouble() const
   {
      return theTrouble;
   }

   std::optional<std::string> read(const std::string &name) const override;
   bool write(const std::string &name, const std::string &text) override;
   std::string where() const override
   {
      return theFolder.where();
   }

   signals:
   // Files of the checkout changed, because commits from the upstream were taken in.
   void changed();
   // Whether the upstream is reachable, or what went wrong, changed.
   void stateChanged();

   private:
   // Commits what was written, takes in the upstream and pushes, one command after another.
   void sync();
   // Sets the checkout up for the window once, before the first commit.
   void prepare();
   void commit();
   void fetch();
   void compare();
   void rebase();
   void push();
   void finish(const QString &trouble);

   // Runs git in the checkout and hands on its exit code and what it printed. A command that runs
   // for longer than a minute is stopped and counts as failed.
   void run(const QStringList &arguments, std::function<void(int, const QString &)> then);
   void setOnline(bool online);

   QString theDirectory;
   Folder theFolder;
   QProcessEnvironment theEnvironment;
   QProcess theGit;
   QTimer theClock;
   QTimer theLimit;
   std::function<void(int, const QString &)> theThen;

   // The files written since the last commit.
   QStringList theWritten;
   // The checkout was set up, a round of keeping in step is under way, and another was asked for
   // while it was.
   bool theReady = false;
   bool theBusy = false;
   bool theAgain = false;
   // How many commits the checkout and the upstream each hold that the other does not.
   int theAhead = 0;
   int theBehind = 0;
   bool theOnline = false;
   QString theTrouble;
};

}  // namespace timelog
