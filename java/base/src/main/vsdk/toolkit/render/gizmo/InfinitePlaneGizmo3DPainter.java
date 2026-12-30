package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef receiver of the primitives
    @param gizmoRef gizmo to present
    @param cameraRef camera that views the gizmo
    */
    /// BORROW: `outRef`, `gizmoRef`, `cameraRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, InfinitePlaneGizmo gizmoRef,
                             Camera cameraRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null || !gizmoRef.isVisible() ) {
            return;
        }
        Vector3Dd[] corners = gizmoRef.buildFrameCorners(cameraRef);

        if ( corners == null ) {
            return;
        }
        ColorRgb color = gizmoRef.getFrameColor();

        if ( color == null ) {
            color = InfinitePlaneGizmo.DEFAULT_FRAME_COLOR;
        }
        for ( int i = 0; i < corners.length; i++ ) {
            outRef.addSegment(corners[i], corners[(i + 1) % corners.length],
                color, LINE_WIDTH, 0.0);
        }
    }
}
