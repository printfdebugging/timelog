#include "timelog/store.hpp"

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

namespace timelog
{

namespace
{

std::vector<std::string> readLines(const std::string &path)
{
   std::vector<std::string> held;
   std::ifstream file(path);
   if (!file) return held;
   std::string line;
   while (std::getline(file, line))
   {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      held.push_back(line);
   }
   return held;
}

bool writeLines(const std::string &path, const std::vector<std::string> &lines)
{
   std::ofstream file(path, std::ios::trunc);
   if (!file) return false;
   for (const auto &line : lines) file << line << "\n";
   return file.good();
}

}  // namespace

Store::Store(std::string directory)
    : theDirectory(std::move(directory))
{
}

std::string Store::homeFromEnvironment()
{
   const char *held = std::getenv("LOGS_HOME");
   return held == nullptr ? std::string() : std::string(held);
}

std::string Store::pathOf(const std::string &name) const
{
   if (theDirectory.empty()) return std::string();
   return (std::filesystem::path(theDirectory) / name).string();
}

void Store::reload()
{
   theError.clear();
   theConfig = Config();
   theEntries.clear();

   if (theDirectory.empty())
   {
      theError = "LOGS_HOME is not set";
      return;
   }

   const std::string configPath = pathOf("config.toml");
   if (!std::filesystem::exists(configPath))
      theError = "no config.toml in " + theDirectory;
   else
      theConfig = readConfig(configPath, &theError);

   theEntries = readEntries(pathOf("log.txt"));
}

std::string Store::configText() const
{
   const std::string path = pathOf("config.toml");
   if (path.empty()) return std::string();
   std::ifstream file(path);
   if (!file) return std::string();
   std::ostringstream held;
   held << file.rdbuf();
   return held.str();
}

bool Store::writeConfig(const std::string &text, std::string *error)
{
   const auto say = [error](const std::string &said)
   {
      if (error != nullptr) *error = said;
      return false;
   };

   const std::string path = pathOf("config.toml");
   if (path.empty()) return say("LOGS_HOME is not set");

   std::string trouble;
   parseConfig(text, &trouble);
   if (!trouble.empty()) return say(trouble);

   std::ofstream file(path, std::ios::trunc);
   if (!file) return say("could not write " + path);
   file << text;
   if (!file.good()) return say("could not write the whole of " + path);
   file.close();

   reload();
   return true;
}

std::string Store::stampNow()
{
   const std::time_t now = std::time(nullptr);
   std::tm held {};
#if defined(_WIN32)
   localtime_s(&held, &now);
#else
   localtime_r(&now, &held);
#endif
   char text[64];
   std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M %z", &held);
   return std::string(text);
}

std::string Store::todayString()
{
   return stampNow().substr(0, 10);
}

int Store::minuteNow()
{
   const std::string stamp = stampNow();
   return std::stoi(stamp.substr(11, 2)) * 60 + std::stoi(stamp.substr(14, 2));
}

bool Store::write(const std::string &text, const std::string &stamp)
{
   const std::string path = pathOf("log.txt");
   if (path.empty()) return false;
   std::vector<std::string> lines = readLines(path);
   lines.push_back(stamp + ": " + text);
   if (!writeLines(path, lines)) return false;
   reload();
   return true;
}

bool Store::writeNow(const std::string &text)
{
   return write(text, stampNow());
}

bool Store::edit(int line, const std::string &text)
{
   const std::string path = pathOf("log.txt");
   if (path.empty()) return false;
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;

   static const std::regex stamp(R"(^(\d{4}-\d{2}-\d{2} \d{2}:\d{2} [-+]\d{4}: ).*$)");
   std::smatch pieces;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   if (!std::regex_match(held, pieces, stamp)) return false;
   held = pieces[1].str() + text;

   if (!writeLines(path, lines)) return false;
   reload();
   return true;
}

bool Store::remove(int line)
{
   const std::string path = pathOf("log.txt");
   if (path.empty()) return false;
   std::vector<std::string> lines = readLines(path);
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   lines.erase(lines.begin() + (line - 1));
   if (!writeLines(path, lines)) return false;
   reload();
   return true;
}

}  // namespace timelog
