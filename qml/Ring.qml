// A ring with a lit quarter turning round it, for a page that has nothing to show until something
// arrives. The ring itself stands still and only the quarter goes round, so the turning is all
// the eye has to follow.

import QtQuick
import QtQuick.Shapes

Item {
   id: ring

   property color colour: Ink.lit
   property real size: 36
   property real thickness: 3

   implicitWidth: ring.size
   implicitHeight: ring.size

   readonly property real radius: (ring.size - ring.thickness) / 2

   Shape {
      anchors.fill: parent
      preferredRendererType: Shape.CurveRenderer

      ShapePath {
         strokeColor: Ink.edge
         strokeWidth: ring.thickness
         fillColor: "transparent"

         PathAngleArc {
            centerX: ring.size / 2
            centerY: ring.size / 2
            radiusX: ring.radius
            radiusY: ring.radius
            startAngle: 0
            sweepAngle: 360
         }
      }
   }

   Shape {
      anchors.fill: parent
      preferredRendererType: Shape.CurveRenderer

      ShapePath {
         strokeColor: ring.colour
         strokeWidth: ring.thickness
         capStyle: ShapePath.RoundCap
         fillColor: "transparent"

         PathAngleArc {
            centerX: ring.size / 2
            centerY: ring.size / 2
            radiusX: ring.radius
            radiusY: ring.radius
            startAngle: -90
            sweepAngle: 90
         }
      }

      // An animator turns the quarter on the render thread, so it keeps going while the page is
      // being built.
      RotationAnimator on rotation {
         from: 0
         to: 360
         duration: 900
         loops: Animation.Infinite
         running: ring.visible
      }
   }
}
