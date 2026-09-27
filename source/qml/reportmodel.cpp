#include "timelog/reportmodel.hpp"

#include "timelog/chart.hpp"
#include "timelog/civil.hpp"

#include <algorithm>

namespace timelog
{

ReportModel::ReportModel(QObject *parent)
    : QAbstractListModel(parent)
{
   connect(&theSubmitter, &Submitter::done, this, [this](bool sent, int status, const QString &message)
           {
      theOutcomeGood = sent;
      if (sent)
         theOutcome = QStringLiteral("sent %1 to %2 (%3)").arg(QString::fromStdString(theCategory), address(), QString::number(status));
      else if (status != 0)
         theOutcome = QStringLiteral("not sent: %1 (%2)").arg(message, QString::number(status));
      else
         theOutcome = QStringLiteral("not sent: %1").arg(message);
      // Whether there is anything to send turns on whether a request is already running, so the
      // page has to hear that the one that was running has stopped.
      emit sendingChanged();
      emit reportChanged(); });
}

void ReportModel::setSource(const Config &config, std::vector<Entry> entries)
{
   theConfig = config;
   theEntries = std::move(entries);

   // A category the configuration named a server for is the only thing this page can do anything
   // with, so the first of them is what it opens on.
   const QStringList named = categories();
   if (theCategory.empty() || !named.contains(QString::fromStdString(theCategory)))
      theCategory = named.isEmpty() ? std::string() : named.first().toStdString();

   rebuild();
}

void ReportModel::setDate(const std::string &date)
{
   if (date == theDate) return;
   theDate = date;
   rebuild();
}

void ReportModel::setSpan(int span)
{
   const int wanted = std::max(0, std::min(2, span));
   if (wanted == theSpan) return;
   theSpan = wanted;
   emit periodChanged();
   rebuild();
}

void ReportModel::setCategory(const QString &category)
{
   if (category.toStdString() == theCategory) return;
   theCategory = category.toStdString();
   rebuild();
}

QStringList ReportModel::categories() const
{
   QStringList held;
   for (const auto &target : theConfig.servers) held.append(QString::fromStdString(target.category));
   return held;
}

void ReportModel::bounds(std::string *first, std::string *last) const
{
   if (theDate.empty() || !isDate(theDate))
   {
      first->clear();
      last->clear();
      return;
   }

   if (theSpan == 0)
   {
      *first = theDate;
      *last = theDate;
      return;
   }

   if (theSpan == 1)
   {
      // A week runs Monday to Sunday, which is the week a timesheet is kept in.
      const int weekday = weekdayOf(theDate);
      *first = shiftDate(theDate, -((weekday + 6) % 7));
      *last = shiftDate(*first, 6);
      return;
   }

   int year = 0, month = 0, day = 0;
   splitDate(theDate, &year, &month, &day);
   *first = dateString(year, month, 1);
   *last = dateString(year, month, daysInMonth(year, month));
}

void ReportModel::rebuild()
{
   std::string first;
   std::string last;
   bounds(&first, &last);

   beginResetModel();
   theReport = theCategory.empty() || first.empty() ? Report() : buildReport(theConfig, theEntries, theCategory, first, last);
   if (theReport.category.empty())
   {
      theReport.category = theCategory;
      theReport.first = first;
      theReport.last = last;
   }
   endResetModel();

   // A period that has moved under a question is a different question, so the asking starts again.
   theAsking = false;
   emit reportChanged();
   emit sendingChanged();
}

QString ReportModel::periodText() const
{
   if (theReport.first.empty()) return QString();
   int year = 0, month = 0, day = 0;
   splitDate(theReport.first, &year, &month, &day);

   if (theSpan == 0) return QStringLiteral("%1 %2").arg(QString::fromStdString(dayLabel(theReport.first)), QString::number(year));
   if (theSpan == 2) return QStringLiteral("%1 %2").arg(QString::fromStdString(monthName(month)), QString::number(year));

   int lastYear = 0, lastMonth = 0, lastDay = 0;
   splitDate(theReport.last, &lastYear, &lastMonth, &lastDay);
   return QStringLiteral("%1 to %2 %3").arg(QString::fromStdString(dayLabel(theReport.first)), QString::fromStdString(dayLabel(theReport.last)), QString::number(lastYear));
}

QString ReportModel::totalText() const
{
   int minutes = 0;
   for (const auto &day : theReport.days)
      for (const auto &line : day.lines) minutes += line.minutes;
   return QString::fromStdString(spanText(minutes));
}

QString ReportModel::address() const
{
   const ServerTarget *target = theConfig.serverFor(theCategory);
   if (target == nullptr) return QString();
   const std::string url = fromEnvironment(target->url);
   if (url.empty()) return QString();
   std::string verb = fromEnvironment(target->method);
   if (verb.empty()) verb = "POST";
   return QStringLiteral("%1 %2").arg(QString::fromStdString(verb), QString::fromStdString(url));
}

QString ReportModel::credentials() const
{
   const ServerTarget *target = theConfig.serverFor(theCategory);
   if (target == nullptr || target->authHeader.empty()) return QStringLiteral("no Authorization header");

   // The value itself is never shown. What is worth saying is whether there will be one and where
   // it is coming from.
   if (target->authHeader.size() > 1 && target->authHeader.front() == '$')
   {
      const QString name = QString::fromStdString(target->authHeader.substr(1));
      return fromEnvironment(target->authHeader).empty() ? QStringLiteral("%1 is not set in the environment").arg(name) : QStringLiteral("Authorization from %1").arg(name);
   }
   return QStringLiteral("Authorization written out in the configuration");
}

bool ReportModel::credentialsInTheFile() const
{
   const ServerTarget *target = theConfig.serverFor(theCategory);
   return target != nullptr && !target->authHeader.empty() && target->authHeader.front() != '$';
}

bool ReportModel::anythingToSend() const
{
   return !theReport.days.empty() && !address().isEmpty() && !theSubmitter.running();
}

QString ReportModel::askText() const
{
   if (theReport.days.empty()) return QString();
   const QString many = theReport.days.size() == 1 ? QStringLiteral("1 day") : QStringLiteral("%1 days").arg(theReport.days.size());
   return QStringLiteral("send %1 for %2, %3 to %4?")
       .arg(QString::fromStdString(theCategory), many, QString::fromStdString(dayLabel(theReport.days.front().date)), QString::fromStdString(dayLabel(theReport.days.back().date)));
}

QString ReportModel::dateAfter(int by) const
{
   if (theDate.empty()) return QString();
   if (theSpan == 0) return QString::fromStdString(shiftDate(theDate, by));
   if (theSpan == 1) return QString::fromStdString(shiftDate(theDate, by * 7));

   int year = 0, month = 0, day = 0;
   splitDate(theDate, &year, &month, &day);
   int moved = year * 12 + (month - 1) + by;
   const int wantedYear = moved / 12;
   const int wantedMonth = moved % 12 + 1;
   return QString::fromStdString(dateString(wantedYear, wantedMonth, std::min(day, daysInMonth(wantedYear, wantedMonth))));
}

void ReportModel::ask()
{
   if (!anythingToSend()) return;
   theAsking = true;
   theOutcome.clear();
   emit sendingChanged();
}

void ReportModel::cancel()
{
   if (!theAsking) return;
   theAsking = false;
   emit sendingChanged();
}

void ReportModel::confirm()
{
   if (!theAsking) return;
   theAsking = false;

   const ServerTarget *target = theConfig.serverFor(theCategory);
   if (target == nullptr)
   {
      theOutcomeGood = false;
      theOutcome = QStringLiteral("not sent: the configuration names no server for %1").arg(QString::fromStdString(theCategory));
      emit sendingChanged();
      return;
   }

   theOutcome = QStringLiteral("sending...");
   theOutcomeGood = false;
   emit sendingChanged();
   theSubmitter.send(*target, reportFields(theReport));
   emit sendingChanged();
   emit reportChanged();
}

int ReportModel::rowCount(const QModelIndex &parent) const
{
   return parent.isValid() ? 0 : static_cast<int>(theReport.days.size());
}

QVariant ReportModel::data(const QModelIndex &index, int role) const
{
   if (index.row() < 0 || index.row() >= static_cast<int>(theReport.days.size())) return QVariant();
   const ReportDay &day = theReport.days[static_cast<size_t>(index.row())];

   switch (role)
   {
      case DateRole:
         return QString::fromStdString(day.date);
      case DayRole:
         return QStringLiteral("%1 %2").arg(QString::fromStdString(shortWeekdayName(weekdayOf(day.date))), QString::fromStdString(dayLabel(day.date)));
      case BodyRole:
         return QString::fromStdString(day.body);
      case SpentRole:
      {
         int minutes = 0;
         for (const auto &line : day.lines) minutes += line.minutes;
         return QString::fromStdString(spanText(minutes));
      }
      default:
         return QVariant();
   }
}

QHash<int, QByteArray> ReportModel::roleNames() const
{
   return {
      { DateRole, "date" },
      { DayRole, "day" },
      { BodyRole, "body" },
      { SpentRole, "spent" },
   };
}

}  // namespace timelog
