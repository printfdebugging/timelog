// Lucide's info: a circle with a line of writing under a dot. Drawn rather than typed, for the
// same reason the chevron is -- two strokes of a known width rather than whatever weight a text
// font gives a glyph.
//
// The shape is a circle of 10 about 12,12, a stroke from 12,16 up to 12,12, and a dot at 12,8.
// The box is 24.

import QtQuick
import QtQuick.Shapes

Item {
   id: mark

   property color colour: Ink.faint
   property real size: 16
   property real thickness: 2

   implicitWidth: mark.size
   implicitHeight: mark.size

   readonly property real scale: mark.size / 24

   Shape {
      anchors.fill: parent
      preferredRendererType: Shape.CurveRenderer

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         joinStyle: ShapePath.RoundJoin
         fillColor: "transparent"

         PathAngleArc {
            centerX: 12 * mark.scale
            centerY: 12 * mark.scale
            radiusX: 10 * mark.scale
            radiusY: 10 * mark.scale
            startAngle: 0
            sweepAngle: 360
         }
      }

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         fillColor: "transparent"

         startX: 12 * mark.scale
         startY: 16 * mark.scale

         PathLine {
            x: 12 * mark.scale
            y: 12 * mark.scale
         }

         // The dot over it, which the round cap paints where the line has no length of its own.
         PathMove {
            x: 12 * mark.scale
            y: 8 * mark.scale
         }

         PathLine {
            x: 12.01 * mark.scale
            y: 8 * mark.scale
         }
      }
   }
}
