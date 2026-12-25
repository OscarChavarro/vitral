package vsdk.toolkit.render;

// Java basic classes
import java.util.ArrayList;

// VSDK classes
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.curve.ParametricCurve;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Line sets that present a `ParametricCurve`: each segment of the curve
(segments ending at a `BREAK` point are skipped, as the point after them) is
approximated by the polyline of `ParametricCurve.calculatePoints`.

- `paintPolylines`: the polylines (unlit, one color).
- `paintVertexCrosses`: the vertices of the polylines as small crosses
  along the three axes (the points of a curve).
- `paintControlPoints`: the control points of the curve as crosses on the
  xy plane, and the lines from each point to its tangent (Bezier and
  Hermite) points; `paintPointCrosses` the first point of each element of a
  list of control points.
- `calculateInteriorContours`: the closed contours that bound the interior
  of a planar curve (i.e. a glyph), split at each `BREAK`, for a polygon
  tessellator.
*/
public final class ParametricCurvePainter
{
    public static final double LINE_WIDTH = 1.0;
    public static final ColorRgb VERTEX_CROSS_COLOR = new ColorRgb(1, 0, 0);
    /// Half size of the vertex crosses, relative to the size of the curve
    public static final double VERTEX_CROSS_SIZE_FACTOR = 0.01;
    public static final double VERTEX_CROSS_LINE_WIDTH = 2.0;
    /// Half size of the control point crosses
    public static final double CONTROL_POINT_HALF_SIZE = 0.02;
    public static final ColorRgb CONTROL_LINE_COLOR = new ColorRgb(1, 1, 0);
    public static final ColorRgb CONTROL_CENTER_POINT_COLOR = new ColorRgb(1, 0, 0);
    public static final ColorRgb CONTROL_TANGENT_POINT_COLOR = new ColorRgb(0, 1, 0);

    private ParametricCurvePainter()
    {
    }

    /**
    @param curve a curve
    @return the polylines of its segments, in order (none if it has less
    than two points)
    */
    public static ArrayList<ArrayList<Vector3Dd>> calculatePolylines(
        ParametricCurve curve)
    {
        ArrayList<ArrayList<Vector3Dd>> polylines =
            new ArrayList<ArrayList<Vector3Dd>>();

        if ( curve == null || curve.getTypes() == null ) {
            return polylines;
        }
        for ( int i = 1; i < curve.getTypes().size(); i++ ) {
            if ( curve.getTypes().get(i).intValue() == ParametricCurve.BREAK ) {
                i++;
                continue;
            }
            polylines.add(curve.calculatePoints(i, false));
        }
        return polylines;
    }

    /**
    Adds the segments of the polylines of the curve.
    */
    public static void paintPolylines(GizmoPrimitiveSink out,
                                      ParametricCurve curve, ColorRgb color)
    {
        for ( ArrayList<Vector3Dd> polyline : calculatePolylines(curve) ) {
            for ( int j = 0; j + 1 < polyline.size(); j++ ) {
                out.addSegment(polyline.get(j), polyline.get(j + 1), color,
                    LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds, for each vertex of the polylines, segments along x, y and z
    centered at it, of half size `VERTEX_CROSS_SIZE_FACTOR` times the largest
    side of the bounding box of the vertices.
    */
    public static void paintVertexCrosses(GizmoPrimitiveSink out,
                                          ParametricCurve curve)
    {
        ArrayList<Vector3Dd> vertices = new ArrayList<Vector3Dd>();
        for ( ArrayList<Vector3Dd> polyline : calculatePolylines(curve) ) {
            vertices.addAll(polyline);
        }
        if ( vertices.isEmpty() ) {
            return;
        }
        double[] minmax = new double[] {
            Double.MAX_VALUE, Double.MAX_VALUE, Double.MAX_VALUE,
            -Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE
        };
        for ( Vector3Dd v : vertices ) {
            minmax[0] = Math.min(minmax[0], v.x());
            minmax[1] = Math.min(minmax[1], v.y());
            minmax[2] = Math.min(minmax[2], v.z());
            minmax[3] = Math.max(minmax[3], v.x());
            minmax[4] = Math.max(minmax[4], v.y());
            minmax[5] = Math.max(minmax[5], v.z());
        }
        double size = Math.max(minmax[3] - minmax[0],
            Math.max(minmax[4] - minmax[1], minmax[5] - minmax[2]));
        double h = Math.max(size, 1e-6) * VERTEX_CROSS_SIZE_FACTOR;
        Vector3Dd[] axes = {
            new Vector3Dd(h, 0, 0), new Vector3Dd(0, h, 0), new Vector3Dd(0, 0, h)
        };

        for ( Vector3Dd v : vertices ) {
            for ( Vector3Dd a : axes ) {
                out.addSegment(v.subtract(a), v.add(a), VERTEX_CROSS_COLOR,
                    VERTEX_CROSS_LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds an x shaped cross on the xy plane, of half size
    `CONTROL_POINT_HALF_SIZE`, centered at p: the segment from (+h, -h) to
    (-h, +h), then the one from (+h, +h) to (-h, -h).
    */
    public static void paintCross(GizmoPrimitiveSink out, Vector3Dd p,
                                  ColorRgb color)
    {
        double h = CONTROL_POINT_HALF_SIZE;
        out.addSegment(new Vector3Dd(p.x() + h, p.y() - h, p.z()),
            new Vector3Dd(p.x() - h, p.y() + h, p.z()), color, LINE_WIDTH, 0.0);
        out.addSegment(new Vector3Dd(p.x() + h, p.y() + h, p.z()),
            new Vector3Dd(p.x() - h, p.y() - h, p.z()), color, LINE_WIDTH, 0.0);
    }

    /**
    Adds the mark of the first control point: the closed line through
    (-h, -h), (+h, -h), (-h, +h), (+h, +h) around p (an hourglass).
    */
    public static void paintFirstPointMark(GizmoPrimitiveSink out, Vector3Dd p,
                                           ColorRgb color)
    {
        double h = CONTROL_POINT_HALF_SIZE;
        Vector3Dd[] strip = {
            new Vector3Dd(p.x() - h, p.y() - h, p.z()),
            new Vector3Dd(p.x() + h, p.y() - h, p.z()),
            new Vector3Dd(p.x() - h, p.y() + h, p.z()),
            new Vector3Dd(p.x() + h, p.y() + h, p.z()),
            new Vector3Dd(p.x() - h, p.y() - h, p.z())
        };
        for ( int i = 0; i + 1 < strip.length; i++ ) {
            out.addSegment(strip[i], strip[i + 1], color, LINE_WIDTH, 0.0);
        }
    }

    /**
    Adds a cross at the first point of each element of the list.
    */
    public static void paintPointCrosses(GizmoPrimitiveSink out,
                                         ArrayList<Vector3Dd[]> points)
    {
        for ( int i = 0; i < points.size(); i++ ) {
            paintCross(out, points.get(i)[0], CONTROL_CENTER_POINT_COLOR);
        }
    }

    /**
    Adds a cross at the center point of an element and, for each tangent
    point given, a cross at it and the line from the center point to it.
    */
    private static void paintElement(GizmoPrimitiveSink out, Vector3Dd[] element,
                                     int[] tangentPoints, ColorRgb lineColor,
                                     ColorRgb centerPointColor,
                                     ColorRgb tangentPointColor)
    {
        paintCross(out, element[0], centerPointColor);
        for ( int t : tangentPoints ) {
            paintCross(out, element[t], tangentPointColor);
            out.addSegment(element[0], element[t], lineColor, LINE_WIDTH, 0.0);
        }
    }

    /**
    Adds the control points of the curve: for each point, a cross at it and,
    for Bezier and Hermite points, crosses at its tangent points (the
    outgoing one for the first point, the incoming one for the last point,
    both otherwise) and lines from the point to them; then the mark of the
    first point (see `paintFirstPointMark`).
    */
    public static void paintControlPoints(GizmoPrimitiveSink out,
                                          ParametricCurve curve,
                                          ColorRgb lineColor,
                                          ColorRgb centerPointColor,
                                          ColorRgb tangentPointColor)
    {
        if ( curve == null || curve.getTypes() == null || curve.getTypes().isEmpty() ) {
            return;
        }
        int last = curve.getTypes().size() - 1;

        for ( int i = 0; i <= last; i++ ) {
            int type = curve.getTypes().get(i);
            Vector3Dd[] element = curve.getPoints().get(i);

            if ( type == ParametricCurve.BEZIER || type == ParametricCurve.HERMITE ) {
                int[] tangents;
                if ( i == 0 ) {
                    tangents = new int[] { 2 };
                }
                else if ( i == last ) {
                    tangents = new int[] { 1 };
                }
                else {
                    tangents = new int[] { 1, 2 };
                }
                paintElement(out, element, tangents, lineColor,
                    centerPointColor, tangentPointColor);
            }
            else {
                paintCross(out, element[0], centerPointColor);
            }
            if ( i == 0 ) {
                paintFirstPointMark(out, element[0], centerPointColor);
            }
        }
    }

    /**
    @param curve a planar curve
    @return the contours of its interior: the vertices of its polylines, a
    new contour after each `BREAK`, skipping each vertex closer than
    `VSDK.EPSILON` to the previous one or to the first one of its contour
    (empty contours are not given)
    */
    public static ArrayList<ArrayList<Vector3Dd>> calculateInteriorContours(
        ParametricCurve curve)
    {
        ArrayList<ArrayList<Vector3Dd>> contours =
            new ArrayList<ArrayList<Vector3Dd>>();
        ArrayList<Vector3Dd> contour = new ArrayList<Vector3Dd>();

        if ( curve == null || curve.getTypes() == null ) {
            return contours;
        }
        for ( int i = 1; i < curve.getTypes().size(); i++ ) {
            if ( curve.getTypes().get(i).intValue() == ParametricCurve.BREAK ) {
                i++;
                if ( !contour.isEmpty() ) {
                    contours.add(contour);
                }
                contour = new ArrayList<Vector3Dd>();
                continue;
            }
            ArrayList<Vector3Dd> polyline = curve.calculatePoints(i, false);

            for ( Vector3Dd v : polyline ) {
                if ( contour.isEmpty() ) {
                    contour.add(v);
                }
                else if ( Vector3Dd.distance(v, contour.get(contour.size() - 1)) >
                              VSDK.EPSILON &&
                          Vector3Dd.distance(v, contour.get(0)) > VSDK.EPSILON ) {
                    contour.add(v);
                }
            }
        }
        if ( !contour.isEmpty() ) {
            contours.add(contour);
        }
        return contours;
    }
}
