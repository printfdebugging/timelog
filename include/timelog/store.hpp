// The files of the log, and what may be done to them.
//
// Nothing is kept anywhere but those files, so every view is derived and the same log produces the
// same screen on another machine.

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/files.hpp"
#include "timelog/log.hpp"

namespace timelog
{

class Store
{
   public:
   // The files of a directory on this machine, and none at all where it is empty.
   explicit Store(const std::string &directory);
   explicit Store(std::shared_ptr<Files> files);

   // The files, and nothing where none have been chosen.
   const std::shared_ptr<Files> &files() const
   {
      return theFiles;
   }
   // Where the files are, a directory or a server, and empty where none have been chosen.
   std::string where() const;

   // Reads config.toml and log.txt again. Trouble with the configuration is left in error and
   // the log is read regardless.
   void reload();

   const Config &config() const
   {
      return theConfig;
   }
   const std::vector<Entry> &entries() const
   {
      return theEntries;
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

   // Writes a task that was ticked, tags and words, with the stamp given, and hands back the line
   // of log.txt it went to, or zero where nothing could be written. A line of its own would
   // measure nothing when the last line was written moments before, so where the last line is
   // under the same first tag, and is stamped the same minute or is the line recent names, the
   // task goes on its end after a comma instead. What goes there is the words of the task where
   // the tags of the two are the same, and the task without its first tag where they are not. A
   // line held out of the totals with three asterisks takes nothing.
   int writeTicked(const std::string &task, const std::string &stamp, int recent);

   // Changes the words of the entry on that line of log.txt, leaving its stamp alone.
   bool edit(int line, const std::string &text);

   // Takes the line out of log.txt. An entry measures the stretch from the line above it, so the
   // one that follows takes that time over.
   bool remove(int line);

   // The configuration as it stands in its file, for editing.
   std::string configText() const;

   // Puts the text in config.toml. It is read before it is written, because one that cannot be
   // read must never replace one that can, so where it does not parse the trouble is left in
   // error and the file is not touched.
   bool writeConfig(const std::string &text, std::string *error);

   // The stamp for a moment, as the log writes it.
   static std::string stampNow();
   static std::string todayString();
   static int minuteNow();

   private:
   std::shared_ptr<Files> theFiles;
   Config theConfig;
   std::vector<Entry> theEntries;
   std::string theError;
};

}  // namespace timelog
