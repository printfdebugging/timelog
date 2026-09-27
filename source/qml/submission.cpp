#include "timelog/submission.hpp"

#include "timelog/civil.hpp"

namespace timelog
{

Submission::Submission(QObject *parent)
    : QObject(parent)
{
   connect(&theSubmitter, &Submitter::done, this, [this](bool sent, int status, const QString &message)
           {
      theOutcomeGood = sent;
      if (sent)
         theOutcome = QStringLiteral("sent %1 to %2 (%3)").arg(category(), address(), QString::number(status));
      else if (status != 0)
         theOutcome = QStringLiteral("not sent: %1 (%2)").arg(message, QString::number(status));
      else
         theOutcome = QStringLiteral("not sent: %1").arg(message);
      emit changed(); });
}

void Submission::setSource(const Config &config, std::vector<Entry> entries)
{
   theConfig = config;
   theEntries = std::move(entries);
   if (theOpen) rebuild();
}

bool Submission::begin(const QString &first, const QString &last)
{
   const ServerTarget *target = theConfig.submitTarget();
   if (target == nullptr || !isDate(first.toStdString()) || !isDate(last.toStdString())) return false;

   theFirst = first.toStdString();
   theLast = last.toStdString();
   theOpen = true;
   theAsking = false;
   theOutcome.clear();
   rebuild();
   return true;
}

void Submission::close()
{
   if (!theOpen) return;
   theOpen = false;
   theAsking = false;
   emit changed();
}

void Submission::rebuild()
{
   const ServerTarget *target = theConfig.submitTarget();
   theReport = target == nullptr ? Report() : buildReport(theConfig, theEntries, target->category, theFirst, theLast);
   if (theReport.category.empty() && target != nullptr)
   {
      theReport.category = target->category;
      theReport.first = theFirst;
      theReport.last = theLast;
   }
   emit changed();
}

QString Submission::periodText() const
{
   if (theFirst.empty()) return QString();

   int year = 0, month = 0, day = 0;
   splitDate(theLast, &year, &month, &day);
   if (theFirst == theLast) return QStringLiteral("%1 %2").arg(QString::fromStdString(dayLabel(theFirst)), QString::number(year));
   return QStringLiteral("%1 to %2 %3").arg(QString::fromStdString(dayLabel(theFirst)), QString::fromStdString(dayLabel(theLast)), QString::number(year));
}

QString Submission::text() const
{
   return QString::fromStdString(reportText(theReport));
}

QString Submission::address() const
{
   const ServerTarget *target = theConfig.submitTarget();
   if (target == nullptr) return QString();
   const std::string url = fromEnvironment(target->url);
   if (url.empty()) return QString();
   std::string verb = fromEnvironment(target->method);
   if (verb.empty()) verb = "POST";
   return QStringLiteral("%1 %2").arg(QString::fromStdString(verb), QString::fromStdString(url));
}

QString Submission::credentials() const
{
   const ServerTarget *target = theConfig.submitTarget();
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

bool Submission::credentialsInTheFile() const
{
   const ServerTarget *target = theConfig.submitTarget();
   return target != nullptr && !target->authHeader.empty() && target->authHeader.front() != '$';
}

bool Submission::anythingToSend() const
{
   return !theReport.days.empty() && !address().isEmpty() && !theSubmitter.running();
}

QString Submission::askText() const
{
   if (theReport.days.empty()) return QString();
   const QString many = theReport.days.size() == 1 ? QStringLiteral("1 day") : QStringLiteral("%1 days").arg(theReport.days.size());
   return QStringLiteral("send %1 for %2, %3 to %4?")
       .arg(category(), many, QString::fromStdString(dayLabel(theReport.days.front().date)), QString::fromStdString(dayLabel(theReport.days.back().date)));
}

void Submission::ask()
{
   if (!anythingToSend()) return;
   theAsking = true;
   theOutcome.clear();
   emit changed();
}

void Submission::cancel()
{
   if (!theAsking) return;
   theAsking = false;
   emit changed();
}

void Submission::confirm()
{
   if (!theAsking) return;
   theAsking = false;

   const ServerTarget *target = theConfig.submitTarget();
   if (target == nullptr)
   {
      theOutcomeGood = false;
      theOutcome = QStringLiteral("not sent: the configuration marks no server");
      emit changed();
      return;
   }

   theOutcome = QStringLiteral("sending...");
   theOutcomeGood = false;
   theSubmitter.send(*target, reportFields(theReport));
   emit changed();
}

}  // namespace timelog
