package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Presentation of a transformation matrix, shared by every adapter that draws
it: the images of its three unit axes, from its translation, as one pixel
wide segments in `X_COLOR`, `Y_COLOR` and `Z_COLOR`.
*/
public final class MatrixAxesPainter
{
    public static final ColorRgb X_COLOR = new ColorRgb(1, 0, 0);
    public static final ColorRgb Y_COLOR = new ColorRgb(0, 1, 0);
    public static final ColorRgb Z_COLOR = new ColorRgb(0, 0, 1);

    private MatrixAxesPainter()
    {
    }

    /**
    Adds the segments of the x, y and z axes, in that order.
    @param outRef sink receiving the segments
    @param a the matrix
    */
    /// BORROW: `outRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, Matrix4x4d a)
    {
        if ( outRef == null || a == null ) {
            return;
        }
        Vector3Dd origin = new Vector3Dd(a.get(0, 3), a.get(1, 3), a.get(2, 3));

        addAxis(outRef, a, origin, 0, X_COLOR);
        addAxis(outRef, a, origin, 1, Y_COLOR);
        addAxis(outRef, a, origin, 2, Z_COLOR);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addAxis(GizmoPrimitiveSink outRef, Matrix4x4d a,
                                Vector3Dd origin, int column, ColorRgb color)
    {
        Vector3Dd end = new Vector3Dd(origin.x() + a.get(0, column),
            origin.y() + a.get(1, column), origin.z() + a.get(2, column));

        outRef.addSegment(origin, end, color, 1.0, 0.0);
    }
}
