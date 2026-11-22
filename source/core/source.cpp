#include "timelog/source.hpp"

#include <toml++/toml.hpp>

#include <filesystem>
#include <fstream>

namespace timelog
{

Source readSource(const std::string &path)
{
   Source source;
   toml::table root;
   try
   {
      root = toml::parse_file(path);
   }
   catch (const toml::parse_error &)
   {
      return source;
   }
   source.server = root["server"].value_or(std::string());
   source.directory = root["directory"].value_or(std::string());
   source.sync = root["sync"].value_or(true);
   return source;
}

bool writeSource(const std::string &path, const Source &source)
{
   std::error_code trouble;
   std::filesystem::create_directories(std::filesystem::path(path).parent_path(), trouble);
   toml::table root;
   if (!source.server.empty()) root.insert("server", source.server);
   if (!source.directory.empty())
   {
      root.insert("directory", source.directory);
      root.insert("sync", source.sync);
   }
   std::ofstream file(path, std::ios::trunc);
   if (!file) return false;
   file << root << "\n";
   return file.good();
}

}  // namespace timelog
