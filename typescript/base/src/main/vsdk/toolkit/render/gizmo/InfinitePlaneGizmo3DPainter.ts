import type { Camera } from "../../environment/camera/Camera.js";
import { InfinitePlaneGizmo } from "../../gui/gizmo/InfinitePlaneGizmo.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.InfinitePlaneGizmo3DPainter`.

Builds the primitives of an {@link InfinitePlaneGizmo} (see
`GizmoPrimitiveSink`): the four sides of the square frame that the gizmo
sizes and orients for the camera (see `InfinitePlaneGizmo.buildFrameCorners`),
with its frame color.
*/
export class InfinitePlaneGizmo3DPainter {
    /// Width of the sides of the frame, in pixels
    public static readonly LINE_WIDTH = 2.0;

    private constructor() {}

    /**
    @param out receiver of the primitives
    @param gizmo gizmo to present
    @param camera camera that views the gizmo
    */
    public static paint(out: GizmoPrimitiveSink | null, gizmo: InfinitePlaneGizmo | null, camera: Camera | null): void {
        if (out === null || gizmo === null || camera === null || !gizmo.isVisible()) {
            return;
        }
        const corners = gizmo.buildFrameCorners(camera);

        if (corners === null) {
            return;
        }
        // Java checks for a null frame color, which the TypeScript type rules out
        const color = gizmo.getFrameColor() ?? InfinitePlaneGizmo.DEFAULT_FRAME_COLOR;

        for (let i = 0; i < corners.length; i++) {
            out.addSegment(
                corners[i]!,
                corners[(i + 1) % corners.length]!,
                color,
                InfinitePlaneGizmo3DPainter.LINE_WIDTH,
                0.0,
            );
        }
    }
}
