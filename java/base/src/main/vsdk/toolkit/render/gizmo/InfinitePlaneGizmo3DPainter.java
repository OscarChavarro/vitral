package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InfinitePlaneGizmo;

/**
Builds the primitives of an {@link InfinitePlaneGizmo} (see
`GizmoPrimitiveSink`): the four sides of the square frame that the gizmo
sizes and orients for the camera (see `InfinitePlaneGizmo.buildFrameCorners`),
with its frame color.
*/
public class InfinitePlaneGizmo3DPainter
{
    /// Width of the sides of the frame, in pixels
    public static final double LINE_WIDTH = 2.0;

    private InfinitePlaneGizmo3DPainter()
    {
    }

    /**
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param camera camera that views the gizmo
    */
    public static void paint(GizmoPrimitiveSink out, InfinitePlaneGizmo gizmo,
                             Camera camera)
    {
        if ( out == null || gizmo == null || camera == null || !gizmo.isVisible() ) {
            return;
        }
        Vector3Dd[] corners = gizmo.buildFrameCorners(camera);

        if ( corners == null ) {
            return;
        }
        ColorRgb color = gizmo.getFrameColor();

        if ( color == null ) {
            color = InfinitePlaneGizmo.DEFAULT_FRAME_COLOR;
        }
        for ( int i = 0; i < corners.length; i++ ) {
            out.addSegment(corners[i], corners[(i + 1) % corners.length],
                color, LINE_WIDTH, 0.0);
        }
    }
}
