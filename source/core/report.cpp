#include "timelog/report.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <sstream>

namespace timelog
{

namespace
{

// The piece after the category, which is what is left of an entry once its category has been
// taken off the front.
std::string withoutCategory(const std::string &text, const std::string &category)
{
   const std::string head = category + ": ";
   if (text.size() > head.size() && text.compare(0, head.size(), head) == 0) return text.substr(head.size());
   return text;
}

std::string clockOf(int minutes)
{
   char held[32];
   std::snprintf(held, sizeof(held), "%d:%02d", minutes / 60, minutes % 60);
   return std::string(held);
}

}  // namespace

std::string filedUnder(const Config &config, const std::string &text)
{
   const std::string category = categoryOf(text);
   std::string under = category;

   for (const auto &pair : config.tasks)
   {
      for (const auto &task : pair.second)
      {
         const std::string chain = pair.first + ": " + task;
         if (chain.size() > under.size() && matches(text, chain)) under = chain;
      }
   }

   // A category that lists tasks but none of which fits this entry still says more than its own
   // name, so the piece after it is kept. A category that lists nothing does not.
   const auto listed = config.tasks.find(category);
   if (under == category && listed != config.tasks.end() && !listed->second.empty())
   {
      const std::string rest = withoutCategory(text, category);
      const auto at = rest.find(": ");
      return at == std::string::npos ? rest : rest.substr(0, at);
   }

   return under;
}

Report buildReport(const Config &config, const std::vector<Entry> &entries, const std::string &category, const std::string &first, const std::string &last)
{
   Report report;
   report.category = category;
   report.first = first;
   report.last = last;

   for (const auto &target : config.servers)
   {
      if (target.category != category) continue;
      report.url = target.url;
      report.method = target.method;
   }

   // The days are gathered in date order, and within a day the chains are ordered by how much time
   // went to each, longest first.
   std::map<std::string, std::map<std::string, int>> held;
   for (const auto &entry : entries)
   {
      if (entry.date < first || entry.date > last) continue;
      if (!matches(entry.text, category)) continue;
      held[entry.date][filedUnder(config, entry.text)] += entry.minutes;
   }

   for (const auto &day : held)
   {
      ReportDay row;
      row.date = day.first;
      for (const auto &pair : day.second)
      {
         ReportLine line;
         line.text = withoutCategory(pair.first, category);
         line.minutes = pair.second;
         row.lines.push_back(line);
      }
      std::stable_sort(row.lines.begin(), row.lines.end(), [](const ReportLine &one, const ReportLine &other)
                       { return one.minutes > other.minutes; });

      std::ostringstream body;
      for (size_t at = 0; at < row.lines.size(); ++at)
      {
         if (at > 0) body << "\n";
         body << clockOf(row.lines[at].minutes) << " " << row.lines[at].text;
      }
      row.body = body.str();
      report.days.push_back(row);
   }

   return report;
}

std::string reportText(const Report &report)
{
   std::ostringstream held;
   held << report.category << "  " << report.first << " to " << report.last;
   if (!report.url.empty()) held << "  " << report.method << " " << report.url;
   held << "\n";
   for (const auto &day : report.days)
   {
      held << "\n"
           << day.date << "\n"
           << day.body << "\n";
   }
   return held.str();
}

}  // namespace timelog
