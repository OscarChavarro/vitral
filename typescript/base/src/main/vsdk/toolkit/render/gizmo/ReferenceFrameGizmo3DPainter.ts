import type { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { ReferenceFrameGizmo } from "../../gui/gizmo/ReferenceFrameGizmo.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.ReferenceFrameGizmo3DPainter`.

Builds the primitives of a {@link ReferenceFrameGizmo} (see
`GizmoPrimitiveSink`): its three axes as strips facing the viewer, so they
have the width given by `ReferenceFrameGizmo.getLineWidth`, oriented as the
camera sees them.

The primitives are in the canonical space of the gizmo, where the square
`[-1, 1]` in X and Y covers the area of the gizmo (see
`ReferenceFrameGizmo2DPainter.calculateAreaProjection`), and they are drawn
without the depth test.
*/
export class ReferenceFrameGizmo3DPainter {
    private constructor() {}

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call
    public static paint(
        outRef: GizmoPrimitiveSink | null,
        gizmoRef: ReferenceFrameGizmo | null,
        cameraRotation: Matrix4x4d | null,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRotation === null || !gizmoRef.isVisible()) {
            return;
        }
        for (let axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++) {
            outRef.addStrip(gizmoRef.buildAxisStrip(axis, cameraRotation), gizmoRef.getAxisColor(axis), 1.0);
        }
    }
}
