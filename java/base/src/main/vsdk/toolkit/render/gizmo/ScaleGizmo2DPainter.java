package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.ScaleGizmo;

/**
Presents a {@link ScaleGizmo} as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `ScaleGizmo3DPainter`, the same the OpenGL renderers draw,
projected to the pixels of the viewport (see `Gizmo2DProjector`).
*/
public class ScaleGizmo2DPainter
{
    private ScaleGizmo2DPainter()
    {
    }

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera, transformation matrix and scale set
    @param cameraRef camera of the viewport, with its viewport size updated
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `cameraRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, ScaleGizmo gizmoRef, Camera cameraRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(cameraRef, outRef);

        ScaleGizmo3DPainter.paint(projector, gizmoRef);
    }
}
