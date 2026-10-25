// What the day is meant to be, read from config.toml in the directory of the log.
//
// The tasks table is what may be completed when an entry is written, and it is what an entry is
// filed under: the longest chain in it that the entry sits under. The servers table says where a
// report for a category is submitted.

#pragma once

#include <map>
#include <string>
#include <vector>

namespace timelog
{

struct ServerTarget
{
   std::string category;
   std::string url;
   std::string method = "POST";
   // Whatever goes in the Authorization header of the request, and empty where the far end wants
   // none.
   std::string authHeader;
   // True on the one category the window submits. A configuration that marks none submits
   // nothing, and where it marks several the first of them is the one.
   bool submit = false;
};

struct Config
{
   std::map<std::string, std::vector<std::string>> tasks;
   std::vector<ServerTarget> servers;
   // The iCalendar files the calendar is drawn from, with a leading "~/" already turned into the
   // home directory. Empty where the configuration names none.
   std::vector<std::string> calendars;

   // Every chain that may be completed, as "category: task", with a category that lists nothing
   // standing on its own.
   std::vector<std::string> chains() const;

   // The server named for a category, and nothing where the configuration names none.
   const ServerTarget *serverFor(const std::string &category) const;

   // The server a report is submitted to, which is the first one marked for it, and nothing where
   // none is marked.
   const ServerTarget *submitTarget() const;
};

// What a value out of the configuration stands for. A value opening with a dollar names an
// environment variable and stands for what that holds, so a token never has to sit in the file in
// plain text. A name the environment does not hold stands for nothing.
std::string fromEnvironment(const std::string &value);

// The configuration as read from a TOML file. Trouble is reported by filling error and returning
// a configuration with nothing in it.
Config readConfig(const std::string &path, std::string *error);

// The same from text already in hand, which is what a file is checked with before it replaces one
// that reads. Trouble names the line it is on.
Config parseConfig(const std::string &text, std::string *error);

}  // namespace timelog
