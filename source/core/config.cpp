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

const ServerTarget *Config::submitTarget() const
{
   for (const auto &target : servers)
      if (target.submit) return &target;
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
         if (const auto *submit = (*body)["submit"].as_boolean()) target.submit = submit->get();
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

}  // namespace timelog
