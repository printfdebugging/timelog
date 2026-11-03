#include "timelog/store.hpp"

#include <ctime>
#include <regex>

namespace timelog
{

Store::Store(const std::string &directory)
    : theFiles(directory.empty() ? nullptr : std::make_shared<Folder>(directory))
{
}

Store::Store(std::shared_ptr<Files> files)
    : theFiles(std::move(files))
{
}

std::string Store::where() const
{
   return theFiles ? theFiles->where() : std::string();
}

void Store::reload()
{
   theError.clear();
   theConfig = Config();
   theEntries.clear();

   if (!theFiles)
   {
      theError = "no directory has been chosen";
      return;
   }

   const auto config = theFiles->read("config.toml");
   if (!config)
      theError = "no config.toml in " + where();
   else
   {
      theConfig = parseConfig(*config, &theError);
      if (!theError.empty()) theError = "config.toml in " + where() + ": " + theError;
   }

   theEntries = parseEntries(theFiles->read("log.txt").value_or(std::string()));
}

std::string Store::configText() const
{
   if (!theFiles) return std::string();
   return theFiles->read("config.toml").value_or(std::string());
}

bool Store::writeConfig(const std::string &text, std::string *error)
{
   const auto say = [error](const std::string &said)
   {
      if (error != nullptr) *error = said;
      return false;
   };

   if (!theFiles) return say("no directory has been chosen");

   std::string trouble;
   parseConfig(text, &trouble);
   if (!trouble.empty()) return say(trouble);

   if (!theFiles->write("config.toml", text)) return say("could not write config.toml in " + where());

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
   if (!theFiles) return false;
   std::vector<std::string> lines = splitLines(theFiles->read("log.txt").value_or(std::string()));
   lines.push_back(stamp + ": " + text);
   if (!theFiles->write("log.txt", joinLines(lines))) return false;
   reload();
   return true;
}

bool Store::writeNow(const std::string &text)
{
   return write(text, stampNow());
}

bool Store::edit(int line, const std::string &text)
{
   if (!theFiles) return false;
   std::vector<std::string> lines = splitLines(theFiles->read("log.txt").value_or(std::string()));
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;

   static const std::regex stamp(R"(^(\d{4}-\d{2}-\d{2} \d{2}:\d{2} [-+]\d{4}: ).*$)");
   std::smatch pieces;
   std::string &held = lines[static_cast<size_t>(line - 1)];
   if (!std::regex_match(held, pieces, stamp)) return false;
   held = pieces[1].str() + text;

   if (!theFiles->write("log.txt", joinLines(lines))) return false;
   reload();
   return true;
}

bool Store::remove(int line)
{
   if (!theFiles) return false;
   std::vector<std::string> lines = splitLines(theFiles->read("log.txt").value_or(std::string()));
   if (line < 1 || static_cast<size_t>(line) > lines.size()) return false;
   lines.erase(lines.begin() + (line - 1));
   if (!theFiles->write("log.txt", joinLines(lines))) return false;
   reload();
   return true;
}

}  // namespace timelog
