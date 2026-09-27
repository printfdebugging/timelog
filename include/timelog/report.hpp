// What would be sent for a period.
//
// The format and the transport belong to the person's configuration rather than to the
// application, so this hands over the parsed entries for a period and a body per day and stops
// there. The shape it builds is one form field per day, named by the date, holding "H:MM entry"
// lines sorted longest first with the category prefix stripped.

#pragma once

#include <string>
#include <vector>

#include "timelog/config.hpp"
#include "timelog/log.hpp"

namespace timelog
{

struct ReportLine
{
   std::string text;
   int minutes = 0;
};

struct ReportDay
{
   std::string date;
   std::vector<ReportLine> lines;
   // The lines joined with newlines, which is what goes in the form field.
   std::string body;
};

struct Report
{
   std::string category;
   std::string first;
   std::string last;
   std::string url;
   std::string method;
   std::vector<ReportDay> days;
};

// The chain the entry is counted against, which is the longest one the configuration names that
// the entry sits under.
std::string filedUnder(const Config &config, const std::string &text);

Report buildReport(const Config &config, const std::vector<Entry> &entries, const std::string &category, const std::string &first, const std::string &last);

// The report as the plain text that :Report prints.
std::string reportText(const Report &report);

}  // namespace timelog
