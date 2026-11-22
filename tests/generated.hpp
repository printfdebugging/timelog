// A log as long as years of work, for timing what reads it. Eight categories of six tags each, and
// twelve entries a day from eight in the morning. Every fifth entry is written under its category
// alone, under no configured tag.

#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "timelog/civil.hpp"

namespace timelog::generated
{

inline const std::vector<std::string> &categories()
{
   static const std::vector<std::string> held = { "admin", "office", "upkeep", "reading", "health", "editor", "family", "music" };
   return held;
}

// The tags of each category, three pieces deep: "area0: piece0" to "area5: piece5".
inline std::vector<std::string> pieces()
{
   std::vector<std::string> held;
   for (int at = 0; at < 6; ++at) held.push_back("area" + std::to_string(at) + ": piece" + std::to_string(at));
   return held;
}

// The configuration that names the categories and their tags.
inline std::string config()
{
   std::string text = "[tasks]\n";
   for (const auto &category : categories())
   {
      text += category + " = [";
      const std::vector<std::string> all = pieces();
      for (size_t at = 0; at < all.size(); ++at) text += (at > 0 ? ", \"" : "\"") + all[at] + "\"";
      text += "]\n";
   }
   return text;
}

// The chains the configuration names, as "admin: area0: piece0".
inline std::vector<std::string> tags()
{
   std::vector<std::string> held;
   for (const auto &category : categories())
      for (const auto &piece : pieces()) held.push_back(category + ": " + piece);
   return held;
}

// The log of that many years of 365 days, the last of them the day given, as "2026-11-22".
inline std::string log(int years, const std::string &lastDay)
{
   const std::vector<std::string> chains = tags();
   const int days = years * 365;
   std::string text;
   for (int day = 0; day < days; ++day)
   {
      const std::string date = shiftDate(lastDay, day - days + 1);
      for (int hour = 8; hour < 20; ++hour)
      {
         char stamp[40];
         std::snprintf(stamp, sizeof(stamp), "%s %02d:00 +0000: ", date.c_str(), hour);
         text += stamp;
         if (hour % 5 == 0)
            text += categories()[static_cast<size_t>(hour) % categories().size()] + ": untagged work\n";
         else
            text += chains[static_cast<size_t>(day * 7 + hour * 13) % chains.size()] + ": did something\n";
      }
   }
   return text;
}

}  // namespace timelog::generated
