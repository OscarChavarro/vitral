package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.gui.gizmo.InputGizmo;
import vsdk.toolkit.gui.gizmo.RotateGizmo;
import vsdk.toolkit.gui.viewport.ViewportElementScaler;

/**
Presents a {@link RotateGizmo} as 2D primitives (see `Gizmo2DDrawList`):
the primitives of `RotateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the label with the angle of the swept arc, which the OpenGL presentations
draw too (see `paintArcLabel`).
*/
public class RotateGizmo2DPainter
{
    // Size, in pixels, designed for legacy resolutions
    private static final int BASE_ARC_LABEL_FONT_SIZE = 16;

    private RotateGizmo2DPainter()
    {
    }

    /**
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static void paint(Gizmo2DDrawList out, RotateGizmo gizmo,
                             Camera camera, ViewportElementScaler scaler)
    {
        if ( out == null || gizmo == null || camera == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(camera, out);

        RotateGizmo3DPainter.paint(projector, gizmo);
        paintArcLabel(projector, gizmo, scaler);
    }

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param out list receiving the label
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static void paintArcLabel(Gizmo2DDrawList out, RotateGizmo gizmo,
                                     Camera camera, ViewportElementScaler scaler)
    {
        if ( out == null || gizmo == null || camera == null ) {
            return;
        }
        paintArcLabel(new Gizmo2DProjector(camera, out), gizmo, scaler);
    }

    private static void paintArcLabel(Gizmo2DProjector projector,
                                      RotateGizmo gizmo,
                                      ViewportElementScaler scaler)
    {
        Vector3Dd anchor = gizmo.getArcLabelPosition();

        if ( anchor != null ) {
            double[] p = projector.projectPoint(anchor);

            if ( p != null ) {
                projector.getGizmo2DDrawList().addOverlayLabel((int)p[0], (int)p[1],
                    InputGizmo.format(gizmo.getArcSweepInDegrees(),
                        RotateGizmo.ANGLE_DECIMALS) + "°",
                    gizmo.getArcColor(), scaler.scaleSize(BASE_ARC_LABEL_FONT_SIZE),
                    Gizmo2DDrawList.Alignment.CENTER);
            }
        }
    }
}
