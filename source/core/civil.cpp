#include "timelog/civil.hpp"

#include <algorithm>
#include <array>
#include <cstdio>

namespace timelog
{

// Howard Hinnant's civil calendar arithmetic, which shifts the year to start in March so that the
// leap day falls at the end of it and no branch is needed for February.
long daysFromCivil(int year, int month, int day)
{
   long y = year;
   y -= month <= 2;
   const long era = (y >= 0 ? y : y - 399) / 400;
   const unsigned yearOfEra = static_cast<unsigned>(y - era * 400);
   const unsigned dayOfYear = static_cast<unsigned>((153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1);
   const unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
   return era * 146097 + static_cast<long>(dayOfEra) - 719468;
}

void civilFromDays(long days, int *year, int *month, int *day)
{
   days += 719468;
   const long era = (days >= 0 ? days : days - 146096) / 146097;
   const unsigned dayOfEra = static_cast<unsigned>(days - era * 146097);
   const unsigned yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
   const long y = static_cast<long>(yearOfEra) + era * 400;
   const unsigned dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
   const unsigned shiftedMonth = (5 * dayOfYear + 2) / 153;
   const unsigned dayOfMonth = dayOfYear - (153 * shiftedMonth + 2) / 5 + 1;
   const unsigned realMonth = static_cast<unsigned>(static_cast<int>(shiftedMonth) + (shiftedMonth < 10 ? 3 : -9));

   *year = static_cast<int>(y + (realMonth <= 2));
   *month = static_cast<int>(realMonth);
   *day = static_cast<int>(dayOfMonth);
}

bool isDate(const std::string &date)
{
   if (date.size() < 10) return false;
   for (int at : { 0, 1, 2, 3, 5, 6, 8, 9 })
      if (date[static_cast<size_t>(at)] < '0' || date[static_cast<size_t>(at)] > '9') return false;
   return date[4] == '-' && date[7] == '-';
}

void splitDate(const std::string &date, int *year, int *month, int *day)
{
   *year = std::stoi(date.substr(0, 4));
   *month = std::stoi(date.substr(5, 2));
   *day = std::stoi(date.substr(8, 2));
}

int weekdayOf(const std::string &date)
{
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   // The epoch fell on a Thursday, which is four days into a week that starts on Sunday.
   const long days = daysFromCivil(year, month, day);
   return static_cast<int>(((days % 7) + 11) % 7);
}

int daysInMonth(int year, int month)
{
   static const std::array<int, 12> counts = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
   if (month < 1 || month > 12) return 0;
   if (month == 2)
   {
      const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
      return leap ? 29 : 28;
   }
   return counts[static_cast<size_t>(month - 1)];
}

std::string dateString(int year, int month, int day)
{
   char held[16];
   std::snprintf(held, sizeof(held), "%04d-%02d-%02d", year, month, day);
   return std::string(held);
}

std::string shiftDate(const std::string &date, int by)
{
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   int movedYear = 0, movedMonth = 0, movedDay = 0;
   civilFromDays(daysFromCivil(year, month, day) + by, &movedYear, &movedMonth, &movedDay);
   return dateString(movedYear, movedMonth, movedDay);
}

void periodOf(const std::string &date, Period span, std::string *first, std::string *last)
{
   if (!isDate(date))
   {
      first->clear();
      last->clear();
      return;
   }

   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);

   switch (span)
   {
      case Period::Day:
         *first = date;
         *last = date;
         return;
      case Period::Week:
         *first = shiftDate(date, -((weekdayOf(date) + 6) % 7));
         *last = shiftDate(*first, 6);
         return;
      case Period::Month:
         *first = dateString(year, month, 1);
         *last = dateString(year, month, daysInMonth(year, month));
         return;
      case Period::Year:
         *first = dateString(year, 1, 1);
         *last = dateString(year, 12, 31);
         return;
   }
}

std::string periodStep(const std::string &date, Period span, int by)
{
   if (!isDate(date)) return date;

   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);

   switch (span)
   {
      case Period::Day:
         return shiftDate(date, by);
      case Period::Week:
         return shiftDate(date, by * 7);
      case Period::Month:
      {
         const int moved = year * 12 + (month - 1) + by;
         const int wantedYear = moved / 12;
         const int wantedMonth = moved % 12 + 1;
         return dateString(wantedYear, wantedMonth, std::min(day, daysInMonth(wantedYear, wantedMonth)));
      }
      case Period::Year:
         return dateString(year + by, month, std::min(day, daysInMonth(year + by, month)));
   }
   return date;
}

std::string dayLabel(const std::string &date)
{
   if (!isDate(date)) return date;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   return std::to_string(day) + " " + shortMonthName(month);
}

std::string longDayLabel(const std::string &date)
{
   if (!isDate(date)) return date;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);
   return monthName(month) + " " + std::to_string(day) + ", " + std::to_string(year);
}

int weekNumber(const std::string &date)
{
   if (!isDate(date)) return 0;
   int year = 0, month = 0, day = 0;
   splitDate(date, &year, &month, &day);

   // The Thursday of this week says which year the week belongs to, and the count runs from the
   // first Thursday of that year.
   const long here = daysFromCivil(year, month, day);
   const long thursday = here - ((weekdayOf(date) + 6) % 7) + 3;

   int onYear = 0, onMonth = 0, onDay = 0;
   civilFromDays(thursday, &onYear, &onMonth, &onDay);
   return static_cast<int>((thursday - daysFromCivil(onYear, 1, 1)) / 7 + 1);
}

std::string shortWeekdayName(int weekday)
{
   static const std::array<const char *, 7> names = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
   if (weekday < 0 || weekday > 6) return std::string();
   return std::string(names[static_cast<size_t>(weekday)]);
}

std::string shortMonthName(int month)
{
   static const std::array<const char *, 12> names = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
   if (month < 1 || month > 12) return std::string();
   return std::string(names[static_cast<size_t>(month - 1)]);
}

std::string monthName(int month)
{
   static const std::array<const char *, 12> names = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
   if (month < 1 || month > 12) return std::string();
   return std::string(names[static_cast<size_t>(month - 1)]);
}

}  // namespace timelog
