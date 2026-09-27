// Dates as they are written in the log: a YYYY-MM-DD string and a count of days since the epoch.
// Everything here works on the proleptic Gregorian calendar and never looks at the locale, so the
// same log reads the same way on every machine.

#pragma once

#include <string>

namespace timelog
{

// The number of days from 1970-01-01 to the given civil date. Negative before the epoch.
long daysFromCivil(int year, int month, int day);

// The civil date that many days from 1970-01-01.
void civilFromDays(long days, int *year, int *month, int *day);

// Zero is Sunday, six is Saturday.
int weekdayOf(const std::string &date);

// The number of days in a month, counting the leap day.
int daysInMonth(int year, int month);

// "YYYY-MM-DD" for the three numbers, zero padded.
std::string dateString(int year, int month, int day);

// The date that many days after the one given. A negative count moves back.
std::string shiftDate(const std::string &date, int by);

// Whether the string is a well formed YYYY-MM-DD.
bool isDate(const std::string &date);

// The three numbers of a well formed date.
void splitDate(const std::string &date, int *year, int *month, int *day);

// The stretch a page is looking at.
enum class Period
{
   Day,
   Week,
   Month,
   Year
};

// The first and the last day of the period the date falls in. A week runs Monday to Sunday, which
// is the week a timesheet is kept in.
void periodOf(const std::string &date, Period span, std::string *first, std::string *last);

// The day the period that many periods away is taken around, which is what steps a page.
std::string periodStep(const std::string &date, Period span, int by);

// "25 Sep", which is how a day is named on a page rather than in the log.
std::string dayLabel(const std::string &date);

// "September 21, 2026", the long way a week says which days it covers.
std::string longDayLabel(const std::string &date);

// The week of the year the date falls in, counted the way the calendar counts it: a week runs
// Monday to Sunday and belongs to the year its Thursday falls in, so the first days of January
// may still be the last week of the year before.
int weekNumber(const std::string &date);

// "Mon", "Tue" and so on for the weekday number, and "January" for the month number.
std::string shortWeekdayName(int weekday);
std::string shortMonthName(int month);
std::string monthName(int month);

}  // namespace timelog
