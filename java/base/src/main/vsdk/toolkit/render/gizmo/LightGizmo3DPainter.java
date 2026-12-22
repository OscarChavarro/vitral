package vsdk.toolkit.render.gizmo;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.gui.gizmo.LightGizmoOmniBillboard;
import vsdk.toolkit.gui.gizmo.LightGizmoStyle;
import vsdk.toolkit.media.calligraphic.Calligraphic2DBuffer;

/**
Presentation of the gizmo of a light, shared by every adapter that draws it,
as segments in world coordinates, of the emission color of the light (or
`SELECTED_COLOR`, wider, when it is selected), with a constant apparent size
in the viewport (see `LightGizmoOmniBillboard.calculateWorldHalfSize`):

- `LightGizmoStyle.CROSS`: three segments along the axes, centered at the
  light.
- `LightGizmoStyle.OMNI_BILLBOARD`: the pattern of
  `LightGizmoOmniBillboard.createLinePattern`, centered at the light and
  facing the camera; without a camera, the cross.
*/
public final class LightGizmo3DPainter
{
    public static final ColorRgb SELECTED_COLOR = new ColorRgb(1, 1, 0);
    public static final double LINE_WIDTH = 2.0;
    public static final double SELECTED_LINE_WIDTH = 4.0;

    private LightGizmo3DPainter()
    {
    }

    /**
    @param out sink receiving the segments
    @param light the light
    @param camera camera that views the light, or null
    @param style shape of the gizmo
    @param selected true if the light is selected
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scale factor applied to the size of the gizmo
    */
    public static void paint(GizmoPrimitiveSink out, Light light,
                             Camera camera, LightGizmoStyle style,
                             boolean selected, int viewportWidth,
                             int viewportHeight, double scale)
    {
        if ( out == null || light == null ) {
            return;
        }
        Vector3Dd p = light.getPosition();
        ColorRgb c = selected ? SELECTED_COLOR : light.getEmission();
        double w = selected ? SELECTED_LINE_WIDTH : LINE_WIDTH;
        double halfSize = LightGizmoOmniBillboard.calculateWorldHalfSize(
            camera, p, viewportWidth, viewportHeight) * scale;

        if ( style == LightGizmoStyle.OMNI_BILLBOARD && camera != null ) {
            paintBillboard(out, p, camera, 2.0 * halfSize, c, w);
            return;
        }
        paintCross(out, p, halfSize, c, w);
    }

    /**
    Adds the cross of a light: three segments along x, y and z (in this
    order), centered at p, of half size d.
    @param out sink receiving the segments
    @param p center of the cross
    @param d half size of the cross
    @param c color of the segments
    @param w width of the segments
    */
    public static void paintCross(GizmoPrimitiveSink out, Vector3Dd p,
                                  double d, ColorRgb c, double w)
    {
        out.addSegment(new Vector3Dd(p.x() - d, p.y(), p.z()),
            new Vector3Dd(p.x() + d, p.y(), p.z()), c, w, 0.0);
        out.addSegment(new Vector3Dd(p.x(), p.y() - d, p.z()),
            new Vector3Dd(p.x(), p.y() + d, p.z()), c, w, 0.0);
        out.addSegment(new Vector3Dd(p.x(), p.y(), p.z() - d),
            new Vector3Dd(p.x(), p.y(), p.z() + d), c, w, 0.0);
    }

    private static void paintBillboard(GizmoPrimitiveSink out,
                                       Vector3Dd center, Camera camera,
                                       double worldSize, ColorRgb c,
                                       double w)
    {
        Vector3Dd right = camera.getLeft().multiply(-1.0).normalized();
        Vector3Dd up = camera.getUp().normalized();
        Calligraphic2DBuffer pattern = LightGizmoOmniBillboard.createLinePattern();

        for ( int i = 0; i < pattern.getNumLines(); i++ ) {
            Vector3Dd[] line = pattern.get2DLine(i);

            out.addSegment(
                mapPatternPointToWorld(line[0], center, right, up, worldSize),
                mapPatternPointToWorld(line[1], center, right, up, worldSize),
                c, w, 0.0);
        }
    }

    /**
    @return the point of the pattern (in [0, 1] x [0, 1], centered at
    (0.5, 0.5)) on the plane through the center spanned by right and up
    */
    private static Vector3Dd mapPatternPointToWorld(Vector3Dd point,
                                                    Vector3Dd center,
                                                    Vector3Dd right,
                                                    Vector3Dd up,
                                                    double worldSize)
    {
        double localX = (point.x() - 0.5) * worldSize;
        double localY = (point.y() - 0.5) * worldSize;

        return center.add(right.multiply(localX)).add(up.multiply(localY));
    }
}
