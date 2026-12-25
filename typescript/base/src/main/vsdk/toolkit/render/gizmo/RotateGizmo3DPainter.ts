import { RotateGizmo } from "../../gui/gizmo/RotateGizmo.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.RotateGizmo3DPainter`.

Builds the world space primitives of a {@link RotateGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
visible part of its three axis rings and the camera ring (as strips facing
the camera, with the colors the gizmo gives them) and, while a ring is
dragged, the translucent sector of the swept arc.
*/
export class RotateGizmo3DPainter {
    /// Opacity of the sector of the swept arc
    public static readonly ARC_OPACITY = 0.35;

    private constructor() {}

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call
    public static paint(outRef: GizmoPrimitiveSink | null, gizmoRef: RotateGizmo | null): void {
        if (outRef === null || gizmoRef === null) {
            return;
        }
        for (let ring = 0; ring < RotateGizmo.RING_COUNT; ring++) {
            const color = gizmoRef.getRingColor(ring);
            for (const strip of gizmoRef.buildRingStrips(ring)) {
                outRef.addStrip(strip, color, 1.0);
            }
        }
        outRef.addStrip(gizmoRef.buildCameraRingStrip(), gizmoRef.getCameraRingColor(), 1.0);

        //- Translucent arc -----------------------------------------------
        outRef.addFanAsPolygon(gizmoRef.buildArcFan(), gizmoRef.getArcColor(), RotateGizmo3DPainter.ARC_OPACITY);
    }
}
