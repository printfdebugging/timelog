// What the day is meant to be, read from config.toml under LOGS_HOME.
//
// A group gives a name a label and the prefixes that stand for it. A box is a group, a size and a
// place in an order, and it has no hour of its own. The tasks table is what may be completed when
// an entry is written, and the servers table says where a report for a category is submitted.

#pragma once

#include <map>
#include <string>
#include <vector>

namespace timelog
{

struct Group
{
   std::string name;
   std::string label;
   std::vector<std::string> match;
};

struct Box
{
   std::string group;
   // Set on a box that names its own label or its own prefixes rather than taking the group's.
   std::string label;
   std::vector<std::string> match;
   int hours = 0;
   int minutes = 0;
   // The days of the week the box holds on, in the same words a task's every field takes: a day
   // name, a list of them, or one of "weekdays", "weekends" and "everyday". An empty list holds
   // every day.
   std::vector<std::string> days;
};

struct ServerTarget
{
   std::string category;
   std::string url;
   std::string method = "POST";
   // Whatever goes in the Authorization header of the request, and empty where the far end wants
   // none.
   std::string authHeader;
};

struct Config
{
   std::map<std::string, Group> groups;
   // What happens anyway, whichever box the day is in: food, a shower, the door going. It is never
   // marked wrong and never counts towards the box it happened inside. A box itself asks for one
   // thing and puts up with nothing else.
   std::vector<std::string> natural;
   std::vector<Box> boxes;
   std::map<std::string, std::vector<std::string>> tasks;
   std::vector<ServerTarget> servers;

   // The prefixes a box asks for, which is its own list where it has one and its group's otherwise.
   const std::vector<std::string> &matchOf(const Box &box) const;
   std::string labelOf(const Box &box) const;
   static int minutesOf(const Box &box);

   // Every chain that may be completed, as "category: task", with a category that lists nothing
   // standing on its own.
   std::vector<std::string> chains() const;

   // The server named for a category, and nothing where the configuration names none.
   const ServerTarget *serverFor(const std::string &category) const;
};

// What a value out of the configuration stands for. A value opening with a dollar names an
// environment variable and stands for what that holds, so a token never has to sit in the file in
// plain text. A name the environment does not hold stands for nothing.
std::string fromEnvironment(const std::string &value);

// The configuration as read from a TOML file. Trouble is reported by filling error and returning a
// configuration with no boxes in it.
Config readConfig(const std::string &path, std::string *error);

// The same from text already in hand, which is what a file is checked with before it replaces one
// that reads. Trouble names the line it is on.
Config parseConfig(const std::string &text, std::string *error);

// The configuration written into a directory that has none, so a new log has something to judge
// itself against.
std::string starterConfig();

}  // namespace timelog
