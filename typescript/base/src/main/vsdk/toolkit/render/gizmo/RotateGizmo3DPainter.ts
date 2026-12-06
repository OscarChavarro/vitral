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
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    public static paint(out: GizmoPrimitiveSink | null, gizmo: RotateGizmo | null): void {
        if (out === null || gizmo === null) {
            return;
        }
        for (let ring = 0; ring < RotateGizmo.RING_COUNT; ring++) {
            const color = gizmo.getRingColor(ring);
            for (const strip of gizmo.buildRingStrips(ring)) {
                out.addStrip(strip, color, 1.0);
            }
        }
        out.addStrip(gizmo.buildCameraRingStrip(), gizmo.getCameraRingColor(), 1.0);

        //- Translucent arc -----------------------------------------------
        out.addFanAsPolygon(gizmo.buildArcFan(), gizmo.getArcColor(), RotateGizmo3DPainter.ARC_OPACITY);
    }
}
