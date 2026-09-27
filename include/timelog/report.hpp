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

// One field of the form a report is sent as.
struct ReportField
{
   std::string name;
   std::string value;
};

// The report as the form the far end expects: one field per day, named by the date and holding
// that day's body. A day the period has nothing on for the category is not a field at all, so a
// week with two days worked sends two fields.
std::vector<ReportField> reportFields(const Report &report);

// The fields as the body of an application/x-www-form-urlencoded request.
std::string formBody(const std::vector<ReportField> &fields);

// One piece of such a body, with everything but the unreserved characters written as a percent and
// two digits.
std::string percentEncoded(const std::string &text);

}  // namespace timelog
