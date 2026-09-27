#include "timelog/config.hpp"

#include <toml++/toml.hpp>

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace timelog
{

namespace
{

std::vector<std::string> readStrings(const toml::node *node)
{
   std::vector<std::string> held;
   if (node == nullptr) return held;
   if (const auto *one = node->as_string())
   {
      held.push_back(one->get());
      return held;
   }
   if (const auto *many = node->as_array())
   {
      for (const auto &item : *many)
         if (const auto *text = item.as_string()) held.push_back(text->get());
   }
   return held;
}

}  // namespace

const ServerTarget *Config::serverFor(const std::string &category) const
{
   for (const auto &target : servers)
      if (target.category == category) return &target;
   return nullptr;
}

std::string fromEnvironment(const std::string &value)
{
   if (value.size() < 2 || value.front() != '$') return value;
   const char *held = std::getenv(value.c_str() + 1);
   return held == nullptr ? std::string() : std::string(held);
}

std::vector<std::string> Config::chains() const
{
   std::vector<std::string> held;
   for (const auto &pair : tasks)
   {
      if (pair.second.empty())
      {
         held.push_back(pair.first);
         continue;
      }
      for (const auto &task : pair.second) held.push_back(pair.first + ": " + task);
   }
   return held;
}

Config parseConfig(const std::string &text, std::string *error)
{
   Config held;
   toml::table root;
   try
   {
      root = toml::parse(text);
   }
   catch (const toml::parse_error &trouble)
   {
      if (error != nullptr)
      {
         const auto where = trouble.source().begin;
         *error = "line " + std::to_string(where.line) + ", column " + std::to_string(where.column) + ": " + std::string(trouble.description());
      }
      return held;
   }

   if (const auto *groups = root["groups"].as_table())
   {
      for (const auto &pair : *groups)
      {
         const auto *body = pair.second.as_table();
         if (body == nullptr) continue;
         Group group;
         group.name = std::string(pair.first.str());
         if (const auto *label = (*body)["label"].as_string()) group.label = label->get();
         group.match = readStrings((*body)["match"].node());
         if (group.match.empty()) group.match.push_back(group.name);
         held.groups.emplace(group.name, group);
      }
   }

   if (const auto *tasks = root["tasks"].as_table())
   {
      for (const auto &pair : *tasks)
         held.tasks.emplace(std::string(pair.first.str()), readStrings(&pair.second));
   }

   if (const auto *servers = root["server"].as_table())
   {
      for (const auto &pair : *servers)
      {
         const auto *body = pair.second.as_table();
         if (body == nullptr) continue;
         ServerTarget target;
         target.category = std::string(pair.first.str());
         if (const auto *url = (*body)["url"].as_string()) target.url = url->get();
         if (const auto *method = (*body)["method"].as_string()) target.method = method->get();
         if (const auto *auth = (*body)["auth_header"].as_string()) target.authHeader = auth->get();
         held.servers.push_back(target);
      }
   }

   return held;
}

Config readConfig(const std::string &path, std::string *error)
{
   std::ifstream file(path);
   if (!file)
   {
      if (error != nullptr) *error = "no " + path + " to read";
      return Config();
   }

   std::ostringstream text;
   text << file.rdbuf();
   Config held = parseConfig(text.str(), error);
   if (error != nullptr && !error->empty()) *error = path + ": " + *error;
   return held;
}

std::string starterConfig()
{
   return R"(# config.toml - what the names in the log stand for.
#
# A prefix matches a whole piece of an entry, so office matches "office: cool"
# and never "officework".

[groups.sleep]
label = "Sleep"
match = ["sleep"]

[groups.upkeep]
label = "Upkeep"
match = ["upkeep"]

[groups.reading]
label = "Reading"
match = ["reading"]

[groups.office]
label = "Office"
match = ["office"]

[groups.exercise]
label = "Exercise"
match = ["health"]

[groups.editor]
label = "Editor"
match = ["editor"]

# What may be completed at the point of writing an entry.

[tasks]
upkeep = ["food", "care"]
office = ["cool"]
reading = ["book"]

# Where a report is submitted. A value opening with a dollar names an
# environment variable to read instead of being the value itself, which is
# how a token stays out of this file.
#
# [server.office]
# url = "https://example.invalid/timesheet"
# method = "POST"
# auth_header = "$TIMELOG_OFFICE_TOKEN"
)";
}

}  // namespace timelog
