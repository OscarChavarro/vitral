package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.gui.gizmo.RotateGizmo;

/**
Builds the world space primitives of a {@link RotateGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
visible part of its three axis rings and the camera ring (as strips facing
the camera, with the colors the gizmo gives them) and, while a ring is
dragged, the translucent sector of the swept arc.
*/
public class RotateGizmo3DPainter
{
    /// Opacity of the sector of the swept arc
    public static final double ARC_OPACITY = 0.35;

    private RotateGizmo3DPainter()
    {
    }

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call.
    public static void paint(GizmoPrimitiveSink outRef, RotateGizmo gizmoRef)
    {
        if ( outRef == null || gizmoRef == null ) {
            return;
        }
        for ( int ring = 0; ring < RotateGizmo.RING_COUNT; ring++ ) {
            ColorRgb color = gizmoRef.getRingColor(ring);
            for ( Vector3Dd[] strip : gizmoRef.buildRingStrips(ring) ) {
                outRef.addStrip(strip, color, 1.0);
            }
        }
        outRef.addStrip(gizmoRef.buildCameraRingStrip(), gizmoRef.getCameraRingColor(), 1.0);

        //- Translucent arc -----------------------------------------------
        outRef.addFanAsPolygon(gizmoRef.buildArcFan(), gizmoRef.getArcColor(), ARC_OPACITY);
    }
}
