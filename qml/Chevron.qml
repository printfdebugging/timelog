// The mark that says whether a panel is open. It is drawn rather than typed, because a triangle
// out of a text font is whatever weight that font happens to give it, while two strokes of a known
// width sit at the weight the rest of the page is drawn in.
//
// The shape is Lucide's chevron: the polyline 6,9 to 12,15 to 18,9 in a box of 24, with round ends
// and a stroke of two. It points down when the panel is open and to the right when it is closed.

import QtQuick
import QtQuick.Shapes

Item {
   id: chevron

   property bool open: false
   property color colour: Ink.faint
   property real size: 20
   property real thickness: 2

   implicitWidth: chevron.size
   implicitHeight: chevron.size

   readonly property real scale: chevron.size / 24

   Shape {
      anchors.fill: parent
      preferredRendererType: Shape.CurveRenderer
      rotation: chevron.open ? 0 : -90

      Behavior on rotation {
         NumberAnimation {
            duration: 120
            easing.type: Easing.OutCubic
         }
      }

      ShapePath {
         strokeColor: chevron.colour
         strokeWidth: chevron.thickness
         capStyle: ShapePath.RoundCap
         joinStyle: ShapePath.RoundJoin
         fillColor: "transparent"

         startX: 6 * chevron.scale
         startY: 9 * chevron.scale

         PathLine {
            x: 12 * chevron.scale
            y: 15 * chevron.scale
         }

         PathLine {
            x: 18 * chevron.scale
            y: 9 * chevron.scale
         }
      }
   }
}
