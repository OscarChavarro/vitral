package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Torus;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Points, wires and vertex normals of a torus, on the grid of majorSegments x
minorSegments points at the angles w = 2 pi i / majorSegments (along the
major circle) and v = 2 pi j / minorSegments (along the minor circle), see
`GeometryTessellator.torusPoint` and `GeometryTessellator.torusNormal`. Its
surface is `GeometryTessellator.tessellateTorus` on the same grid.
*/
public final class TorusPainter
{
    public static final ColorRgb POINT_COLOR = new ColorRgb(1, 0, 0);
    public static final ColorRgb WIRE_COLOR = new ColorRgb(1, 1, 1);
    public static final ColorRgb NORMAL_COLOR = new ColorRgb(1, 1, 0);
    /// Length of the vertex normals
    public static final double NORMAL_LENGTH = 0.1;
    public static final double POINT_SIZE = 1.0;
    public static final double LINE_WIDTH = 1.0;

    private TorusPainter()
    {
    }

    /// BORROW: `torusRef`: valid during the call.
    private static Vector3Dd pointAt(Torus torusRef, int i, int j,
                                     int majorSegments, int minorSegments)
    {
        return GeometryTessellator.torusPoint(torusRef.getMajorRadius(),
            torusRef.getMinorRadius(), 2 * Math.PI * i / majorSegments,
            2 * Math.PI * j / minorSegments);
    }

    /**
    Adds a point for each point of the grid, row by row along the major
    circle.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call.
    public static void paintPoints(Gizmo3DDrawList outRef, Torus torusRef,
                                   int majorSegments, int minorSegments)
    {
        for ( int i = 0; i < majorSegments; i++ ) {
            for ( int j = 0; j < minorSegments; j++ ) {
                outRef.addPoint(pointAt(torusRef, i, j, majorSegments, minorSegments),
                    POINT_COLOR, POINT_SIZE, 0.0);
            }
        }
    }

    /**
    Adds, for each point (i, j) of the grid, the segment to (i, j + 1) along
    the minor circle, then the segment to (i + 1, j) along the major circle.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call.
    public static void paintWires(GizmoPrimitiveSink outRef, Torus torusRef,
                                  int majorSegments, int minorSegments)
    {
        for ( int i = 0; i < majorSegments; i++ ) {
            for ( int j = 0; j < minorSegments; j++ ) {
                Vector3Dd p = pointAt(torusRef, i, j, majorSegments, minorSegments);
                outRef.addSegment(p,
                    pointAt(torusRef, i, j + 1, majorSegments, minorSegments),
                    WIRE_COLOR, LINE_WIDTH, 0.0);
                outRef.addSegment(p,
                    pointAt(torusRef, i + 1, j, majorSegments, minorSegments),
                    WIRE_COLOR, LINE_WIDTH, 0.0);
            }
        }
    }

    /**
    Adds, for each point of the grid, a segment of `NORMAL_LENGTH` along its
    unit normal.
    */
    /// BORROW: `outRef`, `torusRef`: valid during the call.
    public static void paintVertexNormals(GizmoPrimitiveSink outRef, Torus torusRef,
                                          int majorSegments, int minorSegments)
    {
        for ( int i = 0; i < majorSegments; i++ ) {
            double w = 2 * Math.PI * i / majorSegments;
            for ( int j = 0; j < minorSegments; j++ ) {
                double v = 2 * Math.PI * j / minorSegments;
                Vector3Dd p = pointAt(torusRef, i, j, majorSegments, minorSegments);
                Vector3Dd n = GeometryTessellator.torusNormal(w, v);
                outRef.addSegment(p, p.add(n.multiply(NORMAL_LENGTH)),
                    NORMAL_COLOR, LINE_WIDTH, 0.0);
            }
        }
    }
}
