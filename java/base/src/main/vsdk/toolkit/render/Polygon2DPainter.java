package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef list receiving the primitives
    @param polygonRef the polygon
    @param qualityRef the configuration
    @param color color of the lines and points
    */
    /// BORROW: `outRef`, `polygonRef`, `qualityRef`: valid during the call.
    public static void paint(Gizmo3DDrawList outRef, Polygon2D polygonRef,
                             RendererConfiguration qualityRef, ColorRgb color)
    {
        if ( outRef == null || polygonRef == null || qualityRef == null ) {
            return;
        }
        if ( qualityRef.isWiresSet() ) {
            paintContours(outRef, polygonRef, color);
        }
        if ( qualityRef.isPointsSet() ) {
            paintVertices(outRef, polygonRef, color);
        }
    }

    /**
    Adds the segments of each contour of more than one vertex, from each
    vertex to the next one, and from the last one to the first one.
    */
    /// BORROW: `outRef`, `polygonRef`: valid during the call.
    public static void paintContours(Gizmo3DDrawList outRef, Polygon2D polygonRef,
                                     ColorRgb color)
    {
        if ( polygonRef.getLoops() == null ) {
            return;
        }
        for ( int i = 0; i < polygonRef.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour contourRef = polygonRef.getLoops().get(i);
            if ( contourRef.getVertices() == null || contourRef.getVertices().size() < 2 ) {
                continue;
            }
            int n = contourRef.getVertices().size();
            for ( int j = 0; j < n; j++ ) {
                int next = (j + 1) % n;
                outRef.addSegment(
                    toSpace(contourRef.getVertices().get(j).getX(), contourRef.getVertices().get(j).getY()),
                    toSpace(contourRef.getVertices().get(next).getX(),
                        contourRef.getVertices().get(next).getY()),
                    color, CONTOUR_LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds the vertices of every contour.
    */
    /// BORROW: `outRef`, `polygonRef`: valid during the call.
    public static void paintVertices(Gizmo3DDrawList outRef, Polygon2D polygonRef,
                                     ColorRgb color)
    {
        if ( polygonRef.getLoops() == null ) {
            return;
        }
        for ( int i = 0; i < polygonRef.getLoops().size(); i++ ) {
            /// BORROW: element of a list; valid in this method.
            _Polygon2DContour contourRef = polygonRef.getLoops().get(i);
            if ( contourRef.getVertices() == null ) {
                continue;
            }
            for ( int j = 0; j < contourRef.getVertices().size(); j++ ) {
                outRef.addPoint(toSpace(contourRef.getVertices().get(j).getX(),
                    contourRef.getVertices().get(j).getY()), color, VERTEX_POINT_SIZE, 0.0);
            }
        }
    }
}
