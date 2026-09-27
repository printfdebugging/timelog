#include "timelog/chartitem.hpp"

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>

#include <algorithm>
#include <cmath>

namespace timelog
{

namespace
{

// The room the numbers down the left and the days along the bottom take.
constexpr qreal theGutter = 52;
constexpr qreal theFooting = 24;
constexpr qreal theCeiling = 12;
constexpr qreal theMargin = 14;

// A hairline is put on a whole pixel. One that lands on a half pixel is spread over two rows of
// them and reads thinner than it is.
QRectF hairline(qreal x, qreal y, qreal wide, qreal high)
{
   return QRectF(std::round(x), std::round(y), std::max(1.0, std::round(wide)), std::max(1.0, std::round(high)));
}

// The slope at each point of a run of values, held back so that the curve through them never rises
// above the higher of two neighbours or falls below the lower. A stacked band drawn from an
// overshooting curve crosses the band under it, which is the one thing the shape must not do.
std::vector<qreal> slopesOf(const std::vector<qreal> &values)
{
   const size_t count = values.size();
   std::vector<qreal> slope(count, 0.0);
   if (count < 2) return slope;

   std::vector<qreal> delta(count - 1, 0.0);
   for (size_t at = 0; at + 1 < count; ++at) delta[at] = values[at + 1] - values[at];

   slope[0] = delta[0];
   slope[count - 1] = delta[count - 2];
   for (size_t at = 1; at + 1 < count; ++at) slope[at] = (delta[at - 1] + delta[at]) / 2;

   for (size_t at = 0; at + 1 < count; ++at)
   {
      if (delta[at] == 0)
      {
         slope[at] = 0;
         slope[at + 1] = 0;
         continue;
      }
      const qreal one = slope[at] / delta[at];
      const qreal other = slope[at + 1] / delta[at];
      const qreal reach = one * one + other * other;
      if (reach > 9)
      {
         const qreal hold = 3 / std::sqrt(reach);
         slope[at] = hold * one * delta[at];
         slope[at + 1] = hold * other * delta[at];
      }
   }

   return slope;
}

}  // namespace

ChartItem::ChartItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
   setAntialiasing(true);
   setRenderTarget(QQuickPaintedItem::FramebufferObject);
}

void ChartItem::setModel(ChartModel *model)
{
   if (model == theModel) return;
   if (theModel != nullptr) disconnect(theModel, nullptr, this, nullptr);
   theModel = model;
   if (theModel != nullptr) connect(theModel, &ChartModel::chartChanged, this, [this]
                                    { update(); });
   emit modelChanged();
   update();
}

void ChartItem::setShape(int shape)
{
   if (shape == theShape) return;
   theShape = shape;
   emit shapeChanged();
   update();
}

void ChartItem::setFirstDay(qreal first)
{
   if (qFuzzyCompare(first, theFirstDay)) return;
   theFirstDay = first;
   emit windowChanged();
   update();
}

void ChartItem::setDaysShown(qreal shown)
{
   const qreal wanted = std::max(2.0, shown);
   if (qFuzzyCompare(wanted, theDaysShown)) return;
   theDaysShown = wanted;
   emit windowChanged();
   update();
}

void ChartItem::setColours(const QVariantList &colours)
{
   theColours = colours;
   emit paletteChanged();
   update();
}

void ChartItem::setPaper(const QColor &colour)
{
   thePaper = colour;
   emit paletteChanged();
   update();
}

void ChartItem::setGrid(const QColor &colour)
{
   theGrid = colour;
   emit paletteChanged();
   update();
}

void ChartItem::setAxis(const QColor &colour)
{
   theAxis = colour;
   emit paletteChanged();
   update();
}

void ChartItem::setInk(const QColor &colour)
{
   theInk = colour;
   emit paletteChanged();
   update();
}

void ChartItem::setFaint(const QColor &colour)
{
   theFaint = colour;
   emit paletteChanged();
   update();
}

void ChartItem::setFace(const QString &face)
{
   theFace = face;
   emit paletteChanged();
   update();
}

void ChartItem::setHoverDay(int day)
{
   if (day == theHoverDay) return;
   theHoverDay = day;
   emit hoverChanged();
   update();
}

void ChartItem::setHoverSeries(int series)
{
   if (series == theHoverSeries) return;
   theHoverSeries = series;
   emit hoverChanged();
   update();
}

void ChartItem::setHoverBelow(bool below)
{
   if (below == theHoverBelow) return;
   theHoverBelow = below;
   emit hoverChanged();
   update();
}

QRectF ChartItem::plot() const
{
   const qreal wide = std::max(20.0, width() - theGutter - theMargin);
   const qreal high = std::max(20.0, height() - theCeiling - theFooting);
   return QRectF(theGutter, theCeiling, wide, high);
}

int ChartItem::rawTop() const
{
   if (theModel == nullptr) return 0;
   const ChartData &chart = theModel->chart();
   if (theShape == 2) return chart.seriesHigh;
   if (theShape == 1) return chart.upHigh;
   return chart.dayHigh;
}

int ChartItem::rawBottom() const
{
   if (theModel == nullptr || theShape != 1) return 0;
   return theModel->chart().downHigh;
}

int ChartItem::hourStep() const
{
   const int hours = std::max(1, (rawTop() + rawBottom() + 59) / 60);
   for (const int step : { 1, 2, 3, 4, 6, 8, 12, 24 })
      if (hours / step <= 5) return step;
   return 24;
}

namespace
{

// Rounded up to a whole number of the step's hours, and nothing at all where there is nothing on
// that side.
int toStep(int minutes, int step)
{
   if (minutes <= 0) return 0;
   const int hours = (minutes + 59) / 60;
   return ((hours + step - 1) / step) * step * 60;
}

}  // namespace

int ChartItem::topMinutes() const
{
   const int step = hourStep();
   const int held = toStep(rawTop(), step);
   // A plot with nothing on either side still needs a scale to draw its lines against.
   return held == 0 && rawBottom() <= 0 ? step * 60 : held;
}

int ChartItem::bottomMinutes() const
{
   return toStep(rawBottom(), hourStep());
}

qreal ChartItem::dayWidth() const
{
   return plot().width() / std::max(2.0, theDaysShown);
}

qreal ChartItem::xOfDay(qreal day) const
{
   return plot().left() + (day + 0.5 - theFirstDay) * dayWidth();
}

qreal ChartItem::yOfMinutes(int minutes) const
{
   const QRectF room = plot();
   const int span = topMinutes() + bottomMinutes();
   if (span <= 0) return room.bottom();
   // The zero line sits as far up the plot as the room the side below it wants, so a shape with
   // nothing under the axis puts it on the bottom as it always was.
   return room.bottom() - static_cast<qreal>(minutes + bottomMinutes()) / span * room.height();
}

QColor ChartItem::colourAt(int at) const
{
   if (at < 0 || at >= theColours.size()) return theFaint;
   return theColours.at(at).value<QColor>();
}

int ChartItem::dayAt(qreal x) const
{
   if (theModel == nullptr) return -1;
   const int count = static_cast<int>(theModel->chart().days.size());
   if (count == 0) return -1;
   const QRectF room = plot();
   if (x < room.left() || x > room.right()) return -1;
   const int at = static_cast<int>(std::floor((x - room.left()) / dayWidth() + theFirstDay));
   if (at < 0 || at >= count) return -1;
   return at;
}

qreal ChartItem::betweenDays(const ChartSeries &one, qreal x) const
{
   const int count = static_cast<int>(one.perDay.size());
   if (count == 0) return 0;

   // A day stands at the middle of its own column, so the whole-number places of this run are the
   // days themselves and what lies between two of them is the line joining the pair.
   const qreal place = (x - plot().left()) / dayWidth() + theFirstDay - 0.5;
   const int lower = std::max(0, std::min(count - 1, static_cast<int>(std::floor(place))));
   const int upper = std::max(0, std::min(count - 1, lower + 1));
   const qreal along = std::max(0.0, std::min(1.0, place - lower));
   return one.perDay[static_cast<size_t>(lower)] * (1 - along) + one.perDay[static_cast<size_t>(upper)] * along;
}

QVariantMap ChartItem::probe(qreal x, qreal y) const
{
   QVariantMap held;
   held["found"] = false;
   held["series"] = -1;
   held["below"] = false;
   held["more"] = 0;

   const int day = dayAt(x);
   if (theModel == nullptr || day < 0) return held;

   const ChartData &chart = theModel->chart();
   const size_t which = static_cast<size_t>(day);
   held["day"] = QString::fromStdString(dayLabel(chart.days[which]));
   held["index"] = day;

   int total = 0;
   for (const auto &one : chart.series) total += one.perDay[which];
   held["total"] = QString::fromStdString(spanText(total));
   held["logged"] = total > 0;

   // Which series the pointer is asking about. It is the band it is inside on a stacked shape and
   // the nearest line on one that is not, and on a day it is over nothing at all there is none.
   size_t hit = 0;
   bool any = false;
   bool under = false;

   if (theShape == 2)
   {
      // A line further off than this is not what the reader is pointing at.
      const qreal reach = 48;
      qreal nearest = reach;
      for (size_t at = 0; at < chart.series.size(); ++at)
      {
         const qreal away = std::abs(y - yOfMinutes(static_cast<int>(std::lround(betweenDays(chart.series[at], x)))));
         if (away < nearest)
         {
            nearest = away;
            hit = at;
            any = true;
         }
      }
   }
   else if (theShape == 1 && y > yOfMinutes(0))
   {
      // Below the line the two sides are measured from, the stack that hangs is the one to walk.
      int below = 0;
      for (size_t at = 0; at < chart.series.size(); ++at)
      {
         const int minutes = chart.series[at].down[which];
         if (minutes <= 0) continue;
         if (y >= yOfMinutes(-below) && y <= yOfMinutes(-below - minutes))
         {
            hit = at;
            any = true;
            under = true;
            break;
         }
         below += minutes;
      }
   }
   else
   {
      // The bands are walked from the axis up, which is the order they are stacked in, so the
      // first one whose height covers the pointer is the one under it.
      const bool split = theShape == 1;
      int above = 0;
      for (size_t at = 0; at < chart.series.size(); ++at)
      {
         const int minutes = split ? chart.series[at].up[which] : chart.series[at].perDay[which];
         if (minutes <= 0) continue;
         if (y >= yOfMinutes(above + minutes) && y <= yOfMinutes(above))
         {
            hit = at;
            any = true;
            break;
         }
         above += minutes;
      }
   }

   if (any)
   {
      held["found"] = true;
      held["series"] = static_cast<int>(hit);
      held["below"] = under;
   }

   // The whole of the day, longest first, so one hover says where the day went rather than only
   // what the band under the pointer was.
   std::vector<std::pair<int, size_t>> order;
   for (size_t at = 0; at < chart.series.size(); ++at)
      if (chart.series[at].perDay[which] > 0) order.push_back({ chart.series[at].perDay[which], at });
   std::sort(order.begin(), order.end(), [](const auto &one, const auto &other)
             {
      if (one.first != other.first) return one.first > other.first;
      return one.second < other.second; });

   std::vector<size_t> shown;
   for (const auto &pair : order)
   {
      if (static_cast<int>(shown.size()) >= theMostRows) break;
      shown.push_back(pair.second);
   }
   // The series the pointer is asking about is always one of the lines, however far down the day
   // it comes, because it is the one the reader wants read back to them.
   if (any && std::find(shown.begin(), shown.end(), hit) == shown.end() && !shown.empty())
   {
      shown.back() = hit;
      std::sort(shown.begin(), shown.end(), [&chart, which](size_t one, size_t other)
                {
         if (chart.series[one].perDay[which] != chart.series[other].perDay[which])
            return chart.series[one].perDay[which] > chart.series[other].perDay[which];
         return one < other; });
   }

   QVariantList rows;
   int left = 0;
   int leftMinutes = 0;
   for (const auto &pair : order)
   {
      if (std::find(shown.begin(), shown.end(), pair.second) != shown.end()) continue;
      left += 1;
      leftMinutes += pair.first;
   }
   for (const size_t at : shown)
   {
      QVariantMap row;
      row["name"] = QString::fromStdString(chart.series[at].name);
      row["spent"] = QString::fromStdString(spanText(chart.series[at].perDay[which]));
      row["colour"] = chart.series[at].colour;
      row["marked"] = any && at == hit;
      rows.append(row);
   }

   held["rows"] = rows;
   held["more"] = left;
   held["moreSpent"] = QString::fromStdString(spanText(leftMinutes));
   return held;
}

void ChartItem::paintGrid(QPainter *painter) const
{
   const QRectF room = plot();
   const int step = hourStep() * 60;
   const int top = topMinutes();
   const int bottom = bottomMinutes();

   QFont font(theFace);
   font.setPixelSize(11);
   painter->setFont(font);

   for (int minutes = -bottom; minutes <= top; minutes += step)
   {
      const qreal y = yOfMinutes(minutes);
      // The line the two sides are measured from is drawn darker than the rest of the grid.
      painter->fillRect(hairline(room.left(), y, room.width(), 1), minutes == 0 ? theAxis : theGrid);
      painter->setPen(theFaint);
      painter->drawText(QRectF(0, y - 9, theGutter - 10, 18), Qt::AlignRight | Qt::AlignVCenter, QString::number(std::abs(minutes) / 60) + "h");
   }
}

void ChartItem::paintDays(QPainter *painter) const
{
   if (theModel == nullptr) return;
   const ChartData &chart = theModel->chart();
   const int count = static_cast<int>(chart.days.size());
   if (count == 0) return;

   const QRectF room = plot();
   QFont font(theFace);
   font.setPixelSize(11);
   painter->setFont(font);
   const QFontMetricsF metrics(font);

   // A label is only drawn where there is room for it and a gap after it, so the axis thins out
   // rather than running its days into one another.
   const qreal wanted = metrics.horizontalAdvance(QStringLiteral("00 Sep")) + 14;
   const int every = std::max(1, static_cast<int>(std::ceil(wanted / dayWidth())));

   painter->setPen(theFaint);
   const int from = std::max(0, static_cast<int>(std::floor(theFirstDay)));
   const int to = std::min(count - 1, static_cast<int>(std::ceil(theFirstDay + theDaysShown)));
   for (int at = from; at <= to; ++at)
   {
      if (at % every != 0) continue;
      const qreal x = xOfDay(at);
      if (x < room.left() - 1 || x > room.right() + 1) continue;
      painter->drawText(QRectF(x - 40, room.bottom() + 4, 80, 16), Qt::AlignHCenter | Qt::AlignTop, QString::fromStdString(dayLabel(chart.days[static_cast<size_t>(at)])));
   }
}

void ChartItem::paintCurves(QPainter *painter) const
{
   const ChartData &chart = theModel->chart();
   const int count = static_cast<int>(chart.days.size());
   const QRectF room = plot();

   const int from = std::max(0, static_cast<int>(std::floor(theFirstDay)) - 1);
   const int to = std::min(count - 1, static_cast<int>(std::ceil(theFirstDay + theDaysShown)) + 1);
   if (to <= from) return;

   const qreal pixelsAMinute = room.height() / (topMinutes() + bottomMinutes());
   const qreal wide = dayWidth();

   // The height of the stack under each series, which is the line the next band sits on.
   std::vector<qreal> below(static_cast<size_t>(to - from + 1), 0.0);

   painter->setRenderHint(QPainter::Antialiasing, true);

   for (const auto &one : chart.series)
   {
      std::vector<qreal> top(below.size(), 0.0);
      for (size_t at = 0; at < top.size(); ++at)
         top[at] = below[at] + one.perDay[static_cast<size_t>(from + static_cast<int>(at))];

      const std::vector<qreal> topSlope = slopesOf(top);
      const std::vector<qreal> bottomSlope = slopesOf(below);

      QPainterPath path;
      path.moveTo(xOfDay(from), room.bottom() - top[0] * pixelsAMinute);
      for (size_t at = 0; at + 1 < top.size(); ++at)
      {
         const qreal x0 = xOfDay(from + static_cast<int>(at));
         const qreal x1 = xOfDay(from + static_cast<int>(at) + 1);
         path.cubicTo(x0 + wide / 3, room.bottom() - (top[at] + topSlope[at] / 3) * pixelsAMinute, x1 - wide / 3, room.bottom() - (top[at + 1] - topSlope[at + 1] / 3) * pixelsAMinute, x1, room.bottom() - top[at + 1] * pixelsAMinute);
      }

      QPainterPath under;
      under.moveTo(xOfDay(to), room.bottom() - below.back() * pixelsAMinute);
      for (size_t at = below.size() - 1; at > 0; --at)
      {
         const qreal x0 = xOfDay(from + static_cast<int>(at));
         const qreal x1 = xOfDay(from + static_cast<int>(at) - 1);
         under.cubicTo(x0 - wide / 3, room.bottom() - (below[at] - bottomSlope[at] / 3) * pixelsAMinute, x1 + wide / 3, room.bottom() - (below[at - 1] + bottomSlope[at - 1] / 3) * pixelsAMinute, x1, room.bottom() - below[at - 1] * pixelsAMinute);
      }

      QPainterPath band = path;
      band.connectPath(under);
      band.closeSubpath();

      const QColor colour = colourAt(one.colour);
      painter->setPen(Qt::NoPen);
      painter->setBrush(colour);
      painter->drawPath(band);

      // The top edge is drawn over the fill in the page colour, which is what keeps one band
      // readable against the next where the two are close in tone.
      QPen edge(thePaper);
      edge.setWidthF(1.0);
      painter->setPen(edge);
      painter->setBrush(Qt::NoBrush);
      painter->drawPath(path);

      below = top;
   }
}

void ChartItem::paintColumns(QPainter *painter) const
{
   const ChartData &chart = theModel->chart();
   const int count = static_cast<int>(chart.days.size());
   const QRectF room = plot();

   const qreal wide = dayWidth();
   const qreal column = std::max(1.0, std::min(44.0, wide * 0.72));

   const int from = std::max(0, static_cast<int>(std::floor(theFirstDay)));
   const int to = std::min(count - 1, static_cast<int>(std::ceil(theFirstDay + theDaysShown)));

   painter->setRenderHint(QPainter::Antialiasing, false);
   painter->setPen(Qt::NoPen);

   for (int day = from; day <= to; ++day)
   {
      const qreal middle = xOfDay(day);
      if (middle < room.left() - column || middle > room.right() + column) continue;

      const qreal left = std::round(middle - column / 2);
      const qreal span = std::max(1.0, std::round(column));

      // The series marked for above the axis stack upward from the line, and the ones marked for
      // below hang from the same line. A day that traded one side for the other shows it as the
      // two moving together.
      int above = 0;
      for (const auto &one : chart.series)
      {
         const int minutes = one.up[static_cast<size_t>(day)];
         if (minutes <= 0) continue;

         const qreal top = std::round(yOfMinutes(above + minutes));
         const qreal bottom = std::round(yOfMinutes(above));
         const qreal high = std::max(1.0, bottom - top);
         // A hairline of the page between one segment and the next tells them apart where two
         // colours meet, and is left out where the segment is too thin to lose a pixel.
         const qreal gap = high >= 4 ? 1 : 0;
         painter->fillRect(QRectF(left, top, span, high - gap), colourAt(one.colour));
         above += minutes;
      }

      int under = 0;
      for (const auto &one : chart.series)
      {
         const int minutes = one.down[static_cast<size_t>(day)];
         if (minutes <= 0) continue;

         const qreal top = std::round(yOfMinutes(-under));
         const qreal bottom = std::round(yOfMinutes(-under - minutes));
         const qreal high = std::max(1.0, bottom - top);
         const qreal gap = high >= 4 ? 1 : 0;
         painter->fillRect(QRectF(left, top, span, high - gap), colourAt(one.colour));
         under += minutes;
      }
   }
}

void ChartItem::paintLines(QPainter *painter) const
{
   const ChartData &chart = theModel->chart();
   const int count = static_cast<int>(chart.days.size());

   const int from = std::max(0, static_cast<int>(std::floor(theFirstDay)) - 1);
   const int to = std::min(count - 1, static_cast<int>(std::ceil(theFirstDay + theDaysShown)) + 1);
   if (to < from) return;

   painter->setRenderHint(QPainter::Antialiasing, true);

   // Nothing here is stacked, so a series is drawn from the axis in its own right and a day it
   // had nothing on sits on the axis.
   for (const auto &one : chart.series)
   {
      QPolygonF run;
      for (int day = from; day <= to; ++day)
         run.append(QPointF(xOfDay(day), yOfMinutes(one.perDay[static_cast<size_t>(day)])));

      QPen stroke(colourAt(one.colour));
      stroke.setWidthF(2.2);
      stroke.setCapStyle(Qt::RoundCap);
      stroke.setJoinStyle(Qt::RoundJoin);
      painter->setPen(stroke);
      painter->setBrush(Qt::NoBrush);
      painter->drawPolyline(run);
   }

   // Every ring is drawn after every line, so a point that falls on another series' line still
   // reads as a point rather than as a break in that line.
   const qreal radius = std::min(4.0, std::max(2.0, dayWidth() * 0.3));
   for (const auto &one : chart.series)
   {
      QPen ring(colourAt(one.colour));
      ring.setWidthF(1.6);
      painter->setPen(ring);
      painter->setBrush(thePaper);
      for (int day = from; day <= to; ++day)
         painter->drawEllipse(QPointF(xOfDay(day), yOfMinutes(one.perDay[static_cast<size_t>(day)])), radius, radius);
   }
}

void ChartItem::paintHover(QPainter *painter) const
{
   if (theModel == nullptr || theHoverDay < 0) return;
   const ChartData &chart = theModel->chart();
   if (theHoverDay >= static_cast<int>(chart.days.size())) return;

   const QRectF room = plot();
   const qreal x = xOfDay(theHoverDay);
   if (x < room.left() || x > room.right()) return;

   painter->setRenderHint(QPainter::Antialiasing, false);
   painter->fillRect(hairline(x, room.top(), 1, room.height()), theAxis);

   if (theHoverSeries < 0 || theHoverSeries >= static_cast<int>(chart.series.size())) return;

   const bool split = theShape == 1;
   const auto runOf = [&chart, this](size_t at)
   {
      const ChartSeries &one = chart.series[at];
      if (theShape != 1) return one.perDay[static_cast<size_t>(theHoverDay)];
      return theHoverBelow ? one.down[static_cast<size_t>(theHoverDay)] : one.up[static_cast<size_t>(theHoverDay)];
   };

   int below = 0;
   for (int at = 0; at < theHoverSeries; ++at) below += runOf(static_cast<size_t>(at));
   const int minutes = runOf(static_cast<size_t>(theHoverSeries));

   if (theShape == 2)
   {
      // A line has no band to outline, so the point in hand is marked by widening its own ring.
      painter->setRenderHint(QPainter::Antialiasing, true);
      const qreal radius = std::min(4.0, std::max(2.0, dayWidth() * 0.3)) + 2;
      QPen ring(theInk);
      ring.setWidthF(1.8);
      painter->setPen(ring);
      painter->setBrush(colourAt(chart.series[static_cast<size_t>(theHoverSeries)].colour));
      painter->drawEllipse(QPointF(x, yOfMinutes(minutes)), radius, radius);
      return;
   }

   // A band of nothing has no height to outline, which a point on the axis does not have to worry
   // about.
   if (minutes <= 0) return;

   const qreal wide = std::max(4.0, std::min(44.0, dayWidth() * 0.72));
   const qreal top = split && theHoverBelow ? std::round(yOfMinutes(-below)) : std::round(yOfMinutes(below + minutes));
   const qreal bottom = split && theHoverBelow ? std::round(yOfMinutes(-below - minutes)) : std::round(yOfMinutes(below));

   QPen mark(theInk);
   mark.setWidth(1);
   painter->setPen(mark);
   painter->setBrush(Qt::NoBrush);
   painter->drawRect(QRectF(std::round(x - wide / 2) + 0.5, top + 0.5, std::round(wide) - 1, std::max(1.0, bottom - top) - 1));
}

void ChartItem::paint(QPainter *painter)
{
   painter->fillRect(QRectF(0, 0, width(), height()), thePaper);
   paintGrid(painter);

   if (theModel != nullptr && !theModel->chart().series.empty())
   {
      painter->save();
      painter->setClipRect(plot().adjusted(0, -theCeiling, 0, 0));
      if (theShape == 1)
         paintColumns(painter);
      else if (theShape == 2)
         paintLines(painter);
      else
         paintCurves(painter);
      painter->restore();
   }

   paintDays(painter);

   painter->save();
   painter->setClipRect(plot().adjusted(0, -theCeiling, 0, 0));
   paintHover(painter);
   painter->restore();
}

}  // namespace timelog
