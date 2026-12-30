package vsdk.toolkit.render;

// VSDK classes
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef sink receiving the segments
    @param camRef the camera
    */
    /// BORROW: `outRef`, `camRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, Camera camRef)
    {
        if ( outRef == null || camRef == null ) {
            return;
        }
        double npd = camRef.getNearPlaneDistance();
        double fpd = camRef.getFarPlaneDistance();
        double xn;
        double yn;
        double xf;
        double yf;

        if ( camRef.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            yn = 2 * npd * Math.tan(Math.toRadians(camRef.getFov()) / 2);
            xn = yn * (camRef.getViewportXSize() / camRef.getViewportYSize());
        }
        else {
            if ( camRef.getViewportXSize() > camRef.getViewportYSize() ) {
                xn = 1;
                yn = camRef.getViewportYSize() / camRef.getViewportXSize();
            }
            else {
                xn = camRef.getViewportXSize() / camRef.getViewportYSize();
                yn = 1;
            }
        }

        xf = xn;
        yf = yn;
        if ( camRef.getProjectionMode() != Camera.PROJECTION_MODE_ORTHOGONAL ) {
            yf = 2 * fpd * Math.tan(Math.toRadians(camRef.getFov()) / 2);
            xf = yf * (camRef.getViewportXSize() / camRef.getViewportYSize());
        }

        double delta = ORIGIN_SIZE;
        double w = ORIGIN_LINE_WIDTH;
        addLine(outRef, 0, 0, 0, delta, 0, 0, ORIGIN_COLOR, w);
        addLine(outRef, 0, -delta, 0, 0, delta, 0, ORIGIN_COLOR, w);
        addLine(outRef, 0, 0, -delta, 0, 0, delta, ORIGIN_COLOR, w);

        addPlane(outRef, npd, xn, yn);
        addPlane(outRef, fpd, xf, yf);

        w = FRUSTUM_LINE_WIDTH;
        addLine(outRef, npd, -xn/2, -yn/2, fpd, -xf/2, -yf/2, FRUSTUM_COLOR, w);
        addLine(outRef, npd, xn/2, -yn/2, fpd, xf/2, -yf/2, FRUSTUM_COLOR, w);
        addLine(outRef, npd, xn/2, yn/2, fpd, xf/2, yf/2, FRUSTUM_COLOR, w);
        addLine(outRef, npd, -xn/2, yn/2, fpd, -xf/2, yf/2, FRUSTUM_COLOR, w);
    }

    /**
    Adds the frame of a plane of the volume, with the cross at its center
    and the arrow pointing up.
    */
    /// BORROW: `outRef`: valid during the call.
    private static void addPlane(GizmoPrimitiveSink outRef, double x, double w,
                                 double h)
    {
        double lw = FRUSTUM_LINE_WIDTH;
        ColorRgb c = FRUSTUM_COLOR;

        addLine(outRef, x, -w/2, -h/2, x, w/2, -h/2, c, lw);
        addLine(outRef, x, w/2, -h/2, x, w/2, h/2, c, lw);
        addLine(outRef, x, w/2, h/2, x, -w/2, h/2, c, lw);
        addLine(outRef, x, -w/2, h/2, x, -w/2, -h/2, c, lw);
        addLine(outRef, x, -w/10, -h/10, x, w/10, h/10, c, lw);
        addLine(outRef, x, w/10, -h/10, x, -w/10, h/10, c, lw);
        addLine(outRef, x, -w/10, h/2, x, 0, h/2 + h/10, c, lw);
        addLine(outRef, x, 0, h/2 + h/10, x, w/10, h/2, c, lw);
    }

    /// BORROW: `outRef`: valid during the call.
    private static void addLine(GizmoPrimitiveSink outRef, double x1, double y1,
                                double z1, double x2, double y2, double z2,
                                ColorRgb color, double lineWidth)
    {
        outRef.addSegment(new Vector3Dd(x1, y1, z1), new Vector3Dd(x2, y2, z2),
            color, lineWidth, 0.0);
    }
}
