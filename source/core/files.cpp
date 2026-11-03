#include "timelog/files.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace timelog
{

Folder::Folder(std::string directory)
    : theDirectory(std::move(directory))
{
}

std::optional<std::string> Folder::read(const std::string &name) const
{
   std::ifstream file(std::filesystem::path(theDirectory) / name);
   if (!file) return std::nullopt;
   std::ostringstream held;
   held << file.rdbuf();
   return held.str();
}

bool Folder::write(const std::string &name, const std::string &text)
{
   std::ofstream file(std::filesystem::path(theDirectory) / name, std::ios::trunc);
   if (!file) return false;
   file << text;
   return file.good();
}

std::vector<std::string> splitLines(const std::string &text)
{
   std::vector<std::string> held;
   std::istringstream lines(text);
   std::string line;
   while (std::getline(lines, line))
   {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      held.push_back(line);
   }
   return held;
}

std::string joinLines(const std::vector<std::string> &lines)
{
   std::string held;
   for (const auto &line : lines) held += line + "\n";
   return held;
}

}  // namespace timelog
