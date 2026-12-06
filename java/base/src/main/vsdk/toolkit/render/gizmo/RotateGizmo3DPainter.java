package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    public static void paint(GizmoPrimitiveSink out, RotateGizmo gizmo)
    {
        if ( out == null || gizmo == null ) {
            return;
        }
        for ( int ring = 0; ring < RotateGizmo.RING_COUNT; ring++ ) {
            ColorRgb color = gizmo.getRingColor(ring);
            for ( Vector3Dd[] strip : gizmo.buildRingStrips(ring) ) {
                out.addStrip(strip, color, 1.0);
            }
        }
        out.addStrip(gizmo.buildCameraRingStrip(), gizmo.getCameraRingColor(), 1.0);

        //- Translucent arc -----------------------------------------------
        out.addFanAsPolygon(gizmo.buildArcFan(), gizmo.getArcColor(), ARC_OPACITY);
    }
}
