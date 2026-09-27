// The breakdown page: where the time of a period went, a group at a time with its rows under it.

#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QtQmlIntegration>

#include <string>
#include <vector>

#include "timelog/breakdown.hpp"
#include "timelog/civil.hpp"
#include "timelog/log.hpp"

namespace timelog
{

class BreakdownModel : public QAbstractListModel
{
   Q_OBJECT
   QML_ELEMENT
   QML_UNCREATABLE("The controller owns the breakdown.")

   // Zero is a day, one a week, two a month, three a year.
   Q_PROPERTY(int span READ span WRITE setSpan NOTIFY periodChanged)
   Q_PROPERTY(QString periodText READ periodText NOTIFY breakdownChanged)
   Q_PROPERTY(int dayCount READ dayCount NOTIFY breakdownChanged)
   Q_PROPERTY(QString totalText READ totalText NOTIFY breakdownChanged)
   Q_PROPERTY(QString unloggedText READ unloggedText NOTIFY breakdownChanged)
   Q_PROPERTY(QString unloggedShare READ unloggedShare NOTIFY breakdownChanged)
   // The day the period is cut off at, which is today where the period has not finished.
   Q_PROPERTY(QString lastText READ lastText NOTIFY breakdownChanged)

   public:
   enum Role
   {
      // True on the row naming a group and false on one of the rows under it.
      IsGroupRole = Qt::UserRole + 1,
      NameRole,
      SpentRole,
      // What the row came to out of the whole period, as it is read.
      ShareTextRole,
      // The row against the largest group of the page. A share of the period would be a sliver on
      // any period longer than a day, so the bar answers how the rows compare with one another
      // while the number beside it answers how much of the period each one was.
      BarRole
   };

   explicit BreakdownModel(QObject *parent = nullptr);

   void setSource(std::vector<Entry> entries);
   void setDate(const std::string &date);

   int span() const
   {
      return static_cast<int>(theSpan);
   }
   void setSpan(int span);
   QString periodText() const;
   int dayCount() const
   {
      return theBreakdown.days;
   }
   QString totalText() const;
   QString unloggedText() const;
   QString unloggedShare() const;
   QString lastText() const;

   // The day the period that many periods away is taken around, which is what steps the page.
   Q_INVOKABLE QString dateAfter(int by) const;

   int rowCount(const QModelIndex &parent = QModelIndex()) const override;
   QVariant data(const QModelIndex &index, int role) const override;
   QHash<int, QByteArray> roleNames() const override;

   signals:
   void periodChanged();
   void breakdownChanged();

   private:
   struct Line
   {
      bool group = false;
      std::string name;
      int minutes = 0;
      double share = 0;
      double bar = 0;
   };

   void rebuild();

   std::vector<Entry> theEntries;
   std::string theDate;
   Period theSpan = Period::Month;

   Breakdown theBreakdown;
   std::vector<Line> theLines;
};

}  // namespace timelog
