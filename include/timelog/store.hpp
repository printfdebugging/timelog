// The directory named by LOGS_HOME, and what may be done to the files in it.
//
// Nothing is kept anywhere but those files, so every view is derived and the same log produces the
// same screen on another machine.

#pragma once

#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"
#include "timelog/tasks.hpp"

namespace timelog
{

class Store
{
   public:
   explicit Store(std::string directory);

   // The directory named by LOGS_HOME, and an empty string where the variable is not set.
   static std::string homeFromEnvironment();

   const std::string &directory() const
   {
      return theDirectory;
   }
   std::string pathOf(const std::string &name) const;

   // Reads config.toml, log.txt and tasks.txt again. Trouble with the configuration is left in
   // error and the rest is read regardless.
   void reload();

   const Config &config() const
   {
      return theConfig;
   }
   const std::vector<Entry> &entries() const
   {
      return theEntries;
   }
   const std::vector<Task> &tasks() const
   {
      return theTasks;
   }
   const std::string &error() const
   {
      return theError;
   }

   // Puts the text on the end of the log with the stamp given, which closes whatever was being
   // done since the line above it. The stamp is passed in rather than read from the clock, so a
   // test can say what time it is.
   bool write(const std::string &text, const std::string &stamp);

   // The same with the stamp taken from the clock now.
   bool writeNow(const std::string &text);

   // Changes the words of the entry on that line of log.txt, leaving its stamp alone.
   bool edit(int line, const std::string &text);

   // Takes the line out of log.txt. An entry measures the stretch from the line above it, so the
   // one that follows takes that time over.
   bool remove(int line);

   // Writes a starter config.toml where the directory has none.
   bool initialise();

   // The text of one of the directory's files, for editing.
   std::string fileText(const std::string &name) const;

   // Puts the text in that file of the directory. The configuration is read before it is written,
   // because one that cannot be read must never replace one that can, so where it does not parse
   // the trouble is left in error and the file on disk is not touched. The task list is free text
   // and takes whatever is typed.
   bool writeFile(const std::string &name, const std::string &text, std::string *error);

   // The stamp for a moment, as the log writes it.
   static std::string stampNow();
   static std::string todayString();
   static int minuteNow();

   private:
   std::string theDirectory;
   Config theConfig;
   std::vector<Entry> theEntries;
   std::vector<Task> theTasks;
   std::string theError;
};

}  // namespace timelog
