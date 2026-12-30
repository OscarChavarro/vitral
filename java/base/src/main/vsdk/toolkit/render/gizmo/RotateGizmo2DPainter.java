package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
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
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call.
    public static void paint(Gizmo2DDrawList outRef, RotateGizmo gizmoRef,
                             Camera cameraRef, ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null ) {
            return;
        }
        Gizmo2DProjector projector = new Gizmo2DProjector(cameraRef, outRef);

        RotateGizmo3DPainter.paint(projector, gizmoRef);
        paintArcLabel(projector, gizmoRef, scalerRef);
    }

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param outRef list receiving the label
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef` (see its owner).
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call.
    public static void paintArcLabel(Gizmo2DDrawList outRef, RotateGizmo gizmoRef,
                                     Camera cameraRef, ViewportElementScaler scalerRef)
    {
        if ( outRef == null || gizmoRef == null || cameraRef == null ) {
            return;
        }
        paintArcLabel(new Gizmo2DProjector(cameraRef, outRef), gizmoRef, scalerRef);
    }

    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call.
    private static void paintArcLabel(Gizmo2DProjector projector,
                                      RotateGizmo gizmoRef,
                                      ViewportElementScaler scalerRef)
    {
        Vector3Dd anchor = gizmoRef.getArcLabelPosition();

        if ( anchor != null ) {
            double[] p = projector.projectPoint(anchor);

            if ( p != null ) {
                projector.getGizmo2DDrawList().addOverlayLabel((int)p[0], (int)p[1],
                    InputGizmo.format(gizmoRef.getArcSweepInDegrees(),
                        RotateGizmo.ANGLE_DECIMALS) + "°",
                    gizmoRef.getArcColor(), scalerRef.scaleSize(BASE_ARC_LABEL_FONT_SIZE),
                    Gizmo2DDrawList.Alignment.CENTER);
            }
        }
    }
}
