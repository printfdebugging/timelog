// The plot itself, drawn with QPainter.
//
// The series and their arithmetic are already in C++, and a pan redraws on every frame, so the
// painting is done where the numbers are rather than handed to a JavaScript canvas a frame at a
// time. The hit testing under the pointer reads the same geometry the painting does, which is the
// other reason the two live in one place.

#pragma once

#include <QColor>
#include <QQuickPaintedItem>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration>

#include "timelog/chartmodel.hpp"

namespace timelog
{

class ChartItem : public QQuickPaintedItem
{
   Q_OBJECT
   QML_ELEMENT

   Q_PROPERTY(timelog::ChartModel *model READ model WRITE setModel NOTIFY modelChanged)
   // Zero draws the stacked curves, one the stacked columns, two the plain lines.
   Q_PROPERTY(int shape READ shape WRITE setShape NOTIFY shapeChanged)
   // The leftmost day on the plot, which a drag moves by a fraction of a day at a time.
   Q_PROPERTY(qreal firstDay READ firstDay WRITE setFirstDay NOTIFY windowChanged)
   Q_PROPERTY(qreal daysShown READ daysShown WRITE setDaysShown NOTIFY windowChanged)
   // One colour per place in the ring, handed in so the palette stays in the one QML file that
   // holds it.
   Q_PROPERTY(QVariantList colours READ colours WRITE setColours NOTIFY paletteChanged)
   Q_PROPERTY(QColor paper READ paper WRITE setPaper NOTIFY paletteChanged)
   Q_PROPERTY(QColor grid READ grid WRITE setGrid NOTIFY paletteChanged)
   Q_PROPERTY(QColor axis READ axis WRITE setAxis NOTIFY paletteChanged)
   Q_PROPERTY(QColor ink READ ink WRITE setInk NOTIFY paletteChanged)
   Q_PROPERTY(QColor faint READ faint WRITE setFaint NOTIFY paletteChanged)
   Q_PROPERTY(QString face READ face WRITE setFace NOTIFY paletteChanged)
   // The day and the series under the pointer, both -1 where it is over neither.
   Q_PROPERTY(int hoverDay READ hoverDay WRITE setHoverDay NOTIFY hoverChanged)
   Q_PROPERTY(int hoverSeries READ hoverSeries WRITE setHoverSeries NOTIFY hoverChanged)
   // True where what the pointer is over is drawn below the axis rather than above it.
   Q_PROPERTY(bool hoverBelow READ hoverBelow WRITE setHoverBelow NOTIFY hoverChanged)

   public:
   // The most lines of a day a tooltip lists before it says how many it has left. Seven is the
   // most any one day of either log to hand holds, so nothing is hidden on a day like the ones
   // there are, and a tooltip of seven lines is under two hundred pixels in a plot of three
   // hundred and fifty.
   static constexpr int theMostRows = 7;

   explicit ChartItem(QQuickItem *parent = nullptr);

   ChartModel *model() const
   {
      return theModel;
   }
   void setModel(ChartModel *model);
   int shape() const
   {
      return theShape;
   }
   void setShape(int shape);
   qreal firstDay() const
   {
      return theFirstDay;
   }
   void setFirstDay(qreal first);
   qreal daysShown() const
   {
      return theDaysShown;
   }
   void setDaysShown(qreal shown);
   QVariantList colours() const
   {
      return theColours;
   }
   void setColours(const QVariantList &colours);
   QColor paper() const
   {
      return thePaper;
   }
   void setPaper(const QColor &colour);
   QColor grid() const
   {
      return theGrid;
   }
   void setGrid(const QColor &colour);
   QColor axis() const
   {
      return theAxis;
   }
   void setAxis(const QColor &colour);
   QColor ink() const
   {
      return theInk;
   }
   void setInk(const QColor &colour);
   QColor faint() const
   {
      return theFaint;
   }
   void setFaint(const QColor &colour);
   QString face() const
   {
      return theFace;
   }
   void setFace(const QString &face);
   int hoverDay() const
   {
      return theHoverDay;
   }
   void setHoverDay(int day);
   int hoverSeries() const
   {
      return theHoverSeries;
   }
   void setHoverSeries(int series);
   bool hoverBelow() const
   {
      return theHoverBelow;
   }
   void setHoverBelow(bool below);

   // The width one day takes on the plot, which is what turns a drag in pixels into days.
   Q_INVOKABLE qreal dayWidth() const;
   // The day the pointer is over, and -1 where it is outside the plot.
   Q_INVOKABLE int dayAt(qreal x) const;
   // What is under the pointer: the day, and the series whose band holds it where there is one.
   Q_INVOKABLE QVariantMap probe(qreal x, qreal y) const;

   // The minutes a series stands at where the pointer is, read along the straight line between the
   // two days either side of it.
   qreal betweenDays(const ChartSeries &one, qreal x) const;

   void paint(QPainter *painter) override;

   signals:
   void modelChanged();
   void shapeChanged();
   void windowChanged();
   void paletteChanged();
   void hoverChanged();

   private:
   QRectF plot() const;
   // The scale reaches this far above the zero line and this far below it, each rounded up to a
   // whole number of hours that divides evenly. A stacked shape is drawn to the busiest day, a
   // shape of plain lines to the busiest single series since no line carries another on its back,
   // and the up and down shape to each of its two sides.
   int topMinutes() const;
   int bottomMinutes() const;
   int rawTop() const;
   int rawBottom() const;
   int hourStep() const;
   qreal xOfDay(qreal day) const;
   qreal yOfMinutes(int minutes) const;
   QColor colourAt(int at) const;

   void paintGrid(QPainter *painter) const;
   void paintDays(QPainter *painter) const;
   void paintCurves(QPainter *painter) const;
   void paintColumns(QPainter *painter) const;
   void paintLines(QPainter *painter) const;
   void paintHover(QPainter *painter) const;

   ChartModel *theModel = nullptr;
   // Plain lines, which is the shape that shows one thing against another rather than the day as a
   // whole. The names are in ChartView, in the order the pills are drawn.
   int theShape = 2;
   qreal theFirstDay = 0;
   qreal theDaysShown = 30;
   QVariantList theColours;
   QColor thePaper = QColor("#002b36");
   QColor theGrid = QColor("#073642");
   QColor theAxis = QColor("#586e75");
   QColor theInk = QColor("#93a1a1");
   QColor theFaint = QColor("#586e75");
   QString theFace = QStringLiteral("monospace");
   int theHoverDay = -1;
   int theHoverSeries = -1;
   bool theHoverBelow = false;
};

}  // namespace timelog
