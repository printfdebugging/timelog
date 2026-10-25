// Where the log is read from: Lucide's plug for a server and its folder for a directory on this
// machine. Drawn rather than typed, like the chevron and the info mark, in a box of 24 scaled to
// the size asked for.

import QtQuick
import QtQuick.Shapes

Item {
   id: mark

   property bool server: false
   property color colour: Ink.faint
   property real size: 16
   property real thickness: 2

   implicitWidth: mark.size
   implicitHeight: mark.size

   Shape {
      width: 24
      height: 24
      scale: mark.size / 24
      transformOrigin: Item.TopLeft
      preferredRendererType: Shape.CurveRenderer

      ShapePath {
         strokeColor: mark.colour
         // The scale thins the stroke along with the shape, so it is drawn that much wider.
         strokeWidth: mark.thickness * 24 / mark.size
         capStyle: ShapePath.RoundCap
         joinStyle: ShapePath.RoundJoin
         fillColor: "transparent"

         PathSvg {
            path: mark.server ? "M12 22v-5 M9 8V2 M15 8V2 M18 8v5a4 4 0 0 1-4 4h-4a4 4 0 0 1-4-4V8Z" : "M20 20a2 2 0 0 0 2-2V8a2 2 0 0 0-2-2h-7.9a2 2 0 0 1-1.69-.9L9.6 3.9A2 2 0 0 0 7.93 3H4a2 2 0 0 0-2 2v13a2 2 0 0 0 2 2Z"
         }
      }
   }
}
