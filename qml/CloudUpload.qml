// Lucide's cloud-upload: a cloud with an arrow rising out of it. Drawn rather than typed, for the
// same reason the chevron is.
//
// The shape is the cloud, which runs from 4,14.899 round a circle of 7 to 15.71,8, along to 17.5
// and round a circle of 4.5 to 20,16.242; then the stem from 12,13 down to 12,21; then the head
// from 8,17 up to 12,13 and down to 16,17. The box is 24.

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

         startX: 4 * mark.scale
         startY: 14.899 * mark.scale

         PathArc {
            x: 15.71 * mark.scale
            y: 8 * mark.scale
            radiusX: 7 * mark.scale
            radiusY: 7 * mark.scale
            useLargeArc: true
            direction: PathArc.Clockwise
         }

         PathLine {
            x: 17.5 * mark.scale
            y: 8 * mark.scale
         }

         PathArc {
            x: 20 * mark.scale
            y: 16.242 * mark.scale
            radiusX: 4.5 * mark.scale
            radiusY: 4.5 * mark.scale
            direction: PathArc.Clockwise
         }
      }

      ShapePath {
         strokeColor: mark.colour
         strokeWidth: mark.thickness
         capStyle: ShapePath.RoundCap
         joinStyle: ShapePath.RoundJoin
         fillColor: "transparent"

         startX: 12 * mark.scale
         startY: 13 * mark.scale

         PathLine {
            x: 12 * mark.scale
            y: 21 * mark.scale
         }

         PathMove {
            x: 8 * mark.scale
            y: 17 * mark.scale
         }

         PathLine {
            x: 12 * mark.scale
            y: 13 * mark.scale
         }

         PathLine {
            x: 16 * mark.scale
            y: 17 * mark.scale
         }
      }
   }
}
