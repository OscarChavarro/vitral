package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.surface.polygon._Polygon2DContour;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

/**
Line and point presentations of a `Polygon2D`, shared by every adapter that
draws them. The polygon lies on the plane y = 0 of the space: its point
(x, y) is the point (x, 0, y) (see `toSpace`).

- `paintContours`: the closed outline of each contour of more than one
  vertex, `CONTOUR_LINE_WIDTH` pixels wide.
- `paintVertices`: the vertices of every contour, of `VERTEX_POINT_SIZE`
  pixels.

The filled polygon (a tessellation of its contours) is left to the
adapters.
*/
public final class Polygon2DPainter
{
    public static final double CONTOUR_LINE_WIDTH = 2.0;
    public static final double VERTEX_POINT_SIZE = 8.0;

    private Polygon2DPainter()
    {
    }

    /**
    @param x first coordinate of a point of the polygon
    @param y second coordinate of a point of the polygon
    @return the point in space, on the plane y = 0
    */
    public static Vector3Dd toSpace(double x, double y)
    {
        return new Vector3Dd(x, 0.0, y);
    }

    /**
    Adds the contours, if the configuration asks for wires, and then the
    vertices, if it asks for points.
    @param out list receiving the primitives
    @param polygon the polygon
    @param quality the configuration
    @param color color of the lines and points
    */
    public static void paint(Gizmo3DDrawList out, Polygon2D polygon,
                             RendererConfiguration quality, ColorRgb color)
    {
        if ( out == null || polygon == null || quality == null ) {
            return;
        }
        if ( quality.isWiresSet() ) {
            paintContours(out, polygon, color);
        }
        if ( quality.isPointsSet() ) {
            paintVertices(out, polygon, color);
        }
    }

    /**
    Adds the segments of each contour of more than one vertex, from each
    vertex to the next one, and from the last one to the first one.
    */
    public static void paintContours(Gizmo3DDrawList out, Polygon2D polygon,
                                     ColorRgb color)
    {
        if ( polygon.getLoops() == null ) {
            return;
        }
        for ( int i = 0; i < polygon.getLoops().size(); i++ ) {
            _Polygon2DContour contour = polygon.getLoops().get(i);
            if ( contour.getVertices() == null || contour.getVertices().size() < 2 ) {
                continue;
            }
            int n = contour.getVertices().size();
            for ( int j = 0; j < n; j++ ) {
                int next = (j + 1) % n;
                out.addSegment(
                    toSpace(contour.getVertices().get(j).getX(), contour.getVertices().get(j).getY()),
                    toSpace(contour.getVertices().get(next).getX(),
                        contour.getVertices().get(next).getY()),
                    color, CONTOUR_LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds the vertices of every contour.
    */
    public static void paintVertices(Gizmo3DDrawList out, Polygon2D polygon,
                                     ColorRgb color)
    {
        if ( polygon.getLoops() == null ) {
            return;
        }
        for ( int i = 0; i < polygon.getLoops().size(); i++ ) {
            _Polygon2DContour contour = polygon.getLoops().get(i);
            if ( contour.getVertices() == null ) {
                continue;
            }
            for ( int j = 0; j < contour.getVertices().size(); j++ ) {
                out.addPoint(toSpace(contour.getVertices().get(j).getX(),
                    contour.getVertices().get(j).getY()), color, VERTEX_POINT_SIZE, 0.0);
            }
        }
    }
}
