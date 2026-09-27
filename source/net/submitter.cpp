#include "timelog/submitter.hpp"

#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>

namespace timelog
{

Submitter::Submitter(QObject *parent)
    : QObject(parent)
    , theNetwork(new QNetworkAccessManager(this))
    , theConnect(new QTimer(this))
    , theWhole(new QTimer(this))
{
   theConnect->setSingleShot(true);
   theConnect->setInterval(theConnectSeconds * 1000);
   theWhole->setSingleShot(true);
   theWhole->setInterval(theWholeSeconds * 1000);

   connect(theConnect, &QTimer::timeout, this, [this]
           { finish(false, 0, QStringLiteral("nothing answered in %1 seconds").arg(theConnectSeconds)); });
   connect(theWhole, &QTimer::timeout, this, [this]
           { finish(false, 0, QStringLiteral("the request was still going after %1 seconds").arg(theWholeSeconds)); });
}

Submitter::~Submitter()
{
   if (theReply != nullptr)
   {
      theReply->disconnect(this);
      theReply->abort();
   }
}

void Submitter::cancel()
{
   if (theReply == nullptr) return;
   finish(false, 0, QStringLiteral("stopped"));
}

void Submitter::send(const ServerTarget &target, const std::vector<ReportField> &fields)
{
   if (theReply != nullptr) return;

   const QUrl address(QString::fromStdString(fromEnvironment(target.url)));
   if (!address.isValid() || address.scheme().isEmpty() || address.host().isEmpty())
   {
      emit done(false, 0, QStringLiteral("the configuration names no address to send to"));
      return;
   }

   std::string verb = fromEnvironment(target.method);
   if (verb.empty()) verb = "POST";
   const std::string auth = fromEnvironment(target.authHeader);

   QNetworkRequest request(address);
   request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
   if (!auth.empty()) request.setRawHeader("Authorization", QByteArray::fromStdString(auth));

   theReply = theNetwork->sendCustomRequest(request, QByteArray::fromStdString(verb), QByteArray::fromStdString(formBody(fields)));
   theConnect->start();
   theWhole->start();

   // Anything at all coming back over the connection says it was made, which is what the short
   // clock was waiting for. The long one runs to the end.
   const auto answered = [this]
   { theConnect->stop(); };
   connect(theReply, &QNetworkReply::metaDataChanged, this, answered);
   connect(theReply, &QNetworkReply::downloadProgress, this, answered);
   connect(theReply, &QNetworkReply::uploadProgress, this, [this](qint64 gone, qint64)
           {
      if (gone > 0) theConnect->stop(); });

   connect(theReply, &QNetworkReply::finished, this, [this]
           {
      if (theReply == nullptr) return;
      const QNetworkReply::NetworkError trouble = theReply->error();
      const QVariant code = theReply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
      const QVariant reason = theReply->attribute(QNetworkRequest::HttpReasonPhraseAttribute);
      const int status = code.isValid() ? code.toInt() : 0;

      // Nothing is called sent unless the far end said so with a status of its own.
      if (trouble == QNetworkReply::NoError && status >= 200 && status <= 299)
      {
         finish(true, status, QStringLiteral("sent"));
         return;
      }
      if (status != 0)
      {
         const QString said = reason.isValid() ? reason.toString() : QString();
         finish(false, status, said.isEmpty() ? QStringLiteral("the far end refused it") : QStringLiteral("the far end said %1").arg(said));
         return;
      }
      finish(false, 0, theReply->errorString()); });
}

void Submitter::finish(bool sent, int status, const QString &message)
{
   theConnect->stop();
   theWhole->stop();

   QNetworkReply *reply = theReply;
   theReply = nullptr;
   if (reply != nullptr)
   {
      reply->disconnect(this);
      if (reply->isRunning()) reply->abort();
      reply->deleteLater();
   }

   emit done(sent, status, message);
}

}  // namespace timelog
