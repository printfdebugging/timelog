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

// The far end takes at most this many characters of words on a line.
constexpr size_t longestLine = 255;
const std::string cutMark = " ...";

// The text as it fits on a line of the report. Text of up to longestLine characters stays as it
// is. Longer text keeps as many characters as leave room for cutMark, and cutMark follows them, so
// the line ends up exactly longestLine characters long. A character is a whole UTF-8 sequence, so
// the cut always falls between two characters.
std::string fitted(const std::string &text)
{
   const size_t kept = longestLine - cutMark.size();
   size_t characters = 0;
   size_t cut = text.size();
   for (size_t at = 0; at < text.size(); ++at)
   {
      // A byte of the form 10xxxxxx continues a character rather than starting one.
      if ((static_cast<unsigned char>(text[at]) & 0xc0) == 0x80) continue;
      if (characters == kept) cut = at;
      ++characters;
      if (characters > longestLine) return text.substr(0, cut) + cutMark;
   }
   return text;
}

std::string clockOf(int minutes)
{
   char held[32];
   std::snprintf(held, sizeof(held), "%d:%02d", minutes / 60, minutes % 60);
   return std::string(held);
}

}  // namespace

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

   // The days are gathered in date order, and within a day the entries are ordered by how much
   // time went to each, longest first. An entry is kept whole but for the category on the front of
   // it, because the words are the report: the person reading it wants to know what was done, not
   // which of the configured tasks it was filed under. Words longer than the far end takes are cut
   // short first, so two entries that read the same once cut share a line.
   std::map<std::string, std::map<std::string, int>> held;
   for (const auto &entry : entries)
   {
      if (entry.date < first || entry.date > last) continue;
      if (!matches(entry.text, category)) continue;
      held[entry.date][fitted(withoutCategory(entry.text, category))] += entry.minutes;
   }

   for (const auto &day : held)
   {
      ReportDay row;
      row.date = day.first;
      for (const auto &pair : day.second)
      {
         ReportLine line;
         line.text = pair.first;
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

std::vector<ReportField> reportFields(const Report &report)
{
   std::vector<ReportField> held;
   for (const auto &day : report.days) held.push_back(ReportField { day.date, day.body });
   return held;
}

std::string percentEncoded(const std::string &text)
{
   static const char *digits = "0123456789ABCDEF";
   std::string held;
   held.reserve(text.size());
   for (const char letter : text)
   {
      const unsigned char one = static_cast<unsigned char>(letter);
      const bool plain = (one >= 'A' && one <= 'Z') || (one >= 'a' && one <= 'z') || (one >= '0' && one <= '9') || one == '-' || one == '.' || one == '_' || one == '~';
      if (plain)
      {
         held.push_back(static_cast<char>(one));
         continue;
      }
      held.push_back('%');
      held.push_back(digits[one >> 4]);
      held.push_back(digits[one & 0x0f]);
   }
   return held;
}

std::string formBody(const std::vector<ReportField> &fields)
{
   std::string held;
   for (const auto &field : fields)
   {
      if (!held.empty()) held.push_back('&');
      held += percentEncoded(field.name);
      held.push_back('=');
      held += percentEncoded(field.value);
   }
   return held;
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
