// Lucide's clipboard-list: a clipboard with two lines of writing on it, each with a dot beside
// it. Drawn rather than typed, for the same reason the chevron is -- two strokes of a known width
// rather than whatever weight a text font gives a glyph.
//
// The shape is the clip, a rounded rectangle from 8,2 by 8 and 4 with a corner of 1; the board,
// which runs from 16,4 round to 8,4 with corners of 2 and the gap the clip sits in; and then the
// two lines from 12 to 16 at heights 11 and 16, with a dot at 8 beside each. The box is 24.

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

         PathRectangle {
            x: 8 * mark.scale
            y: 2 * mark.scale
            width: 8 * mark.scale
            height: 4 * mark.scale
            radius: 1 * mark.scale
         }
      }

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         joinStyle: ShapePath.RoundJoin
         fillColor: "transparent"

         startX: 16 * mark.scale
         startY: 4 * mark.scale

         PathLine {
            x: 18 * mark.scale
            y: 4 * mark.scale
         }

         PathArc {
            x: 20 * mark.scale
            y: 6 * mark.scale
            radiusX: 2 * mark.scale
            radiusY: 2 * mark.scale
            direction: PathArc.Clockwise
         }

         PathLine {
            x: 20 * mark.scale
            y: 20 * mark.scale
         }

         PathArc {
            x: 18 * mark.scale
            y: 22 * mark.scale
            radiusX: 2 * mark.scale
            radiusY: 2 * mark.scale
            direction: PathArc.Clockwise
         }

         PathLine {
            x: 6 * mark.scale
            y: 22 * mark.scale
         }

         PathArc {
            x: 4 * mark.scale
            y: 20 * mark.scale
            radiusX: 2 * mark.scale
            radiusY: 2 * mark.scale
            direction: PathArc.Clockwise
         }

         PathLine {
            x: 4 * mark.scale
            y: 6 * mark.scale
         }

         PathArc {
            x: 6 * mark.scale
            y: 4 * mark.scale
            radiusX: 2 * mark.scale
            radiusY: 2 * mark.scale
            direction: PathArc.Clockwise
         }

         PathLine {
            x: 8 * mark.scale
            y: 4 * mark.scale
         }
      }

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         fillColor: "transparent"

         startX: 12 * mark.scale
         startY: 11 * mark.scale

         PathLine {
            x: 16 * mark.scale
            y: 11 * mark.scale
         }

         PathMove {
            x: 12 * mark.scale
            y: 16 * mark.scale
         }

         PathLine {
            x: 16 * mark.scale
            y: 16 * mark.scale
         }

         // The two dots beside the lines, which the round cap paints where the line has no length
         // of its own.
         PathMove {
            x: 8 * mark.scale
            y: 11 * mark.scale
         }

         PathLine {
            x: 8.01 * mark.scale
            y: 11 * mark.scale
         }

         PathMove {
            x: 8 * mark.scale
            y: 16 * mark.scale
         }

         PathLine {
            x: 8.01 * mark.scale
            y: 16 * mark.scale
         }
      }
   }
}
