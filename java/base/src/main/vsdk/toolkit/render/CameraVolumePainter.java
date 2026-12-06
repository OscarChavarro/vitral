package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.render.gizmo.GizmoPrimitiveSink;

/**
Presentation of the viewing volume of a `Camera`, shared by every adapter
that draws it, as segments in the space of the camera (its origin at the
position of the camera, looking along +x), to be transformed by its rotation
and position:

- The origin: three short segments along the axes, `ORIGIN_LINE_WIDTH`
  pixels wide, in `ORIGIN_COLOR`.
- The volume, `FRUSTUM_LINE_WIDTH` pixels wide, in `FRUSTUM_COLOR`: the
  frames of the near and far planes, each with a cross at its center and an
  arrow pointing up, and the four edges that join them.
*/
public final class CameraVolumePainter
{
    public static final ColorRgb ORIGIN_COLOR = new ColorRgb(1.0, 0.5, 0.5);
    public static final ColorRgb FRUSTUM_COLOR = new ColorRgb(0.0, 1.0, 1.0);
    public static final double ORIGIN_LINE_WIDTH = 1.0;
    public static final double FRUSTUM_LINE_WIDTH = 2.0;
    /// Length of the segments of the origin
    public static final double ORIGIN_SIZE = 0.1;

    private CameraVolumePainter()
    {
    }

    /**
    Adds the segments of the origin and then the ones of the volume.
    @param out sink receiving the segments
    @param cam the camera
    */
    public static void paint(GizmoPrimitiveSink out, Camera cam)
    {
        if ( out == null || cam == null ) {
            return;
        }
        double npd = cam.getNearPlaneDistance();
        double fpd = cam.getFarPlaneDistance();
        double xn;
        double yn;
        double xf;
        double yf;

        if ( cam.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            yn = 2 * npd * Math.tan(Math.toRadians(cam.getFov()) / 2);
            xn = yn * (cam.getViewportXSize() / cam.getViewportYSize());
        }
        else {
            if ( cam.getViewportXSize() > cam.getViewportYSize() ) {
                xn = 1;
                yn = cam.getViewportYSize() / cam.getViewportXSize();
            }
            else {
                xn = cam.getViewportXSize() / cam.getViewportYSize();
                yn = 1;
            }
        }

        xf = xn;
        yf = yn;
        if ( cam.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            yf = 2 * fpd * Math.tan(Math.toRadians(cam.getFov()) / 2);
            xf = yf * (cam.getViewportXSize() / cam.getViewportYSize());
        }

        double delta = ORIGIN_SIZE;
        double w = ORIGIN_LINE_WIDTH;
        addLine(out, 0, 0, 0, delta, 0, 0, ORIGIN_COLOR, w);
        addLine(out, 0, -delta, 0, 0, delta, 0, ORIGIN_COLOR, w);
        addLine(out, 0, 0, -delta, 0, 0, delta, ORIGIN_COLOR, w);

        addPlane(out, npd, xn, yn);
        addPlane(out, fpd, xf, yf);

        w = FRUSTUM_LINE_WIDTH;
        addLine(out, npd, -xn/2, -yn/2, fpd, -xf/2, -yf/2, FRUSTUM_COLOR, w);
        addLine(out, npd, xn/2, -yn/2, fpd, xf/2, -yf/2, FRUSTUM_COLOR, w);
        addLine(out, npd, xn/2, yn/2, fpd, xf/2, yf/2, FRUSTUM_COLOR, w);
        addLine(out, npd, -xn/2, yn/2, fpd, -xf/2, yf/2, FRUSTUM_COLOR, w);
    }

    /**
    Adds the frame of a plane of the volume, with the cross at its center
    and the arrow pointing up.
    */
    private static void addPlane(GizmoPrimitiveSink out, double x, double w,
                                 double h)
    {
        double lw = FRUSTUM_LINE_WIDTH;
        ColorRgb c = FRUSTUM_COLOR;

        addLine(out, x, -w/2, -h/2, x, w/2, -h/2, c, lw);
        addLine(out, x, w/2, -h/2, x, w/2, h/2, c, lw);
        addLine(out, x, w/2, h/2, x, -w/2, h/2, c, lw);
        addLine(out, x, -w/2, h/2, x, -w/2, -h/2, c, lw);
        addLine(out, x, -w/10, -h/10, x, w/10, h/10, c, lw);
        addLine(out, x, w/10, -h/10, x, -w/10, h/10, c, lw);
        addLine(out, x, -w/10, h/2, x, 0, h/2 + h/10, c, lw);
        addLine(out, x, 0, h/2 + h/10, x, w/10, h/2, c, lw);
    }

    private static void addLine(GizmoPrimitiveSink out, double x1, double y1,
                                double z1, double x2, double y2, double z2,
                                ColorRgb color, double lineWidth)
    {
        out.addSegment(new Vector3Dd(x1, y1, z1), new Vector3Dd(x2, y2, z2),
            color, lineWidth, 0.0);
    }
}
