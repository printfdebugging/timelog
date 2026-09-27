// Lucide's square-text: a rounded square with three lines of writing in it. Drawn rather than
// typed, for the same reason the chevron is -- two strokes of a known width rather than whatever
// weight a text font gives a glyph.
//
// The shape is a rounded rectangle from 3,3 to 21,21 with a corner of 2, and three lines running
// from 9 to 15 at heights 8, 12 and 16, in a box of 24.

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
            x: 3 * mark.scale
            y: 3 * mark.scale
            width: 18 * mark.scale
            height: 18 * mark.scale
            radius: 2 * mark.scale
         }
      }

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         fillColor: "transparent"

         startX: 9 * mark.scale
         startY: 8 * mark.scale

         PathLine {
            x: 15 * mark.scale
            y: 8 * mark.scale
         }

         PathMove {
            x: 9 * mark.scale
            y: 12 * mark.scale
         }

         PathLine {
            x: 15 * mark.scale
            y: 12 * mark.scale
         }

         PathMove {
            x: 9 * mark.scale
            y: 16 * mark.scale
         }

         PathLine {
            x: 15 * mark.scale
            y: 16 * mark.scale
         }
      }
   }
}
