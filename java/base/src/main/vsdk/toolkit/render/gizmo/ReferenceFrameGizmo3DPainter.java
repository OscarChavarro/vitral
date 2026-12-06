package vsdk.toolkit.render.gizmo;

import vsdk.toolkit.common.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.gui.gizmo.ReferenceFrameGizmo;

/**
Builds the primitives of a {@link ReferenceFrameGizmo} (see
`GizmoPrimitiveSink`): its three axes as strips facing the viewer, so they
have the width given by `ReferenceFrameGizmo.getLineWidth`, oriented as the
camera sees them.

The primitives are in the canonical space of the gizmo, where the square
`[-1, 1]` in X and Y covers the area of the gizmo (see
`ReferenceFrameGizmo2DPainter.calculateAreaProjection`), and they are drawn
without the depth test.
*/
public class ReferenceFrameGizmo3DPainter
{
    private ReferenceFrameGizmo3DPainter()
    {
    }

    /**
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    */
    public static void paint(GizmoPrimitiveSink out, ReferenceFrameGizmo gizmo,
                             Matrix4x4d cameraRotation)
    {
        if ( out == null || gizmo == null || cameraRotation == null ||
             !gizmo.isVisible() ) {
            return;
        }
        for ( int axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++ ) {
            out.addStrip(gizmo.buildAxisStrip(axis, cameraRotation),
                gizmo.getAxisColor(axis), 1.0);
        }
    }
}
