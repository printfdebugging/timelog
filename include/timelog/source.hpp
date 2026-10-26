// Where the files of the log are found on this machine, kept in a config.toml of its own in the
// configuration directory of the user.
//
//     server = "me@192.168.1.50"
//
// or
//
//     directory = "/home/me/logs"

#pragma once

#include <string>

namespace timelog
{

struct Source
{
   // The machine a timelog server runs on, as ssh takes it.
   std::string server;
   // A directory holding the files themselves.
   std::string directory;
};

// The source the file names, and an empty one where the file is missing or names neither.
Source readSource(const std::string &path);

// Writes the source to the file, making the directory it stands in where there is none.
bool writeSource(const std::string &path, const Source &source);

}  // namespace timelog
