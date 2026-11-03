// Where the files of a log are read from and written to: a directory on this machine, or the files
// of a server, held in memory.
//
// Everything that reads or changes a file of the log does it through here, by the name of the
// file, so none of it has to know which of the two it is talking to.

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace timelog
{

class Files
{
   public:
   virtual ~Files() = default;

   // The whole of a file, and nothing where there is no such file.
   virtual std::optional<std::string> read(const std::string &name) const = 0;

   // Puts the text in the file in place of what it held.
   virtual bool write(const std::string &name, const std::string &text) = 0;

   // Where the files are, for saying so: a directory, or the address of a server.
   virtual std::string where() const = 0;
};

// The files of a directory on this machine. A name that is a whole path stands for that path,
// wherever it is.
class Folder : public Files
{
   public:
   explicit Folder(std::string directory);

   std::optional<std::string> read(const std::string &name) const override;
   bool write(const std::string &name, const std::string &text) override;
   std::string where() const override
   {
      return theDirectory;
   }

   private:
   std::string theDirectory;
};

// A file as its lines, with the ends of the lines taken off, and lines made back into a file.
std::vector<std::string> splitLines(const std::string &text);
std::string joinLines(const std::vector<std::string> &lines);

}  // namespace timelog
