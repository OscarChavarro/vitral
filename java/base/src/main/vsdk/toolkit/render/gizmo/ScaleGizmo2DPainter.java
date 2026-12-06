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
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera, transformation matrix and scale set
    @param camera camera of the viewport, with its viewport size updated
    */
    public static void paint(Gizmo2DDrawList out, ScaleGizmo gizmo, Camera camera)
    {
        if ( out == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(camera, out);

        ScaleGizmo3DPainter.paint(projector, gizmo);
    }
}
