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
    @param outRef receiver of the primitives
    @param gizmoRef gizmo to present
    @param cameraRef camera that views the gizmo
    */
    /// BORROW: `outRef`, `gizmoRef`, `cameraRef`: valid during the call
    public static paint(
        outRef: GizmoPrimitiveSink | null,
        gizmoRef: InfinitePlaneGizmo | null,
        cameraRef: Camera | null,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRef === null || !gizmoRef.isVisible()) {
            return;
        }
        const corners = gizmoRef.buildFrameCorners(cameraRef);

        if (corners === null) {
            return;
        }
        // Java checks for a null frame color, which the TypeScript type rules out
        const color = gizmoRef.getFrameColor() ?? InfinitePlaneGizmo.DEFAULT_FRAME_COLOR;

        for (let i = 0; i < corners.length; i++) {
            outRef.addSegment(
                corners[i]!,
                corners[(i + 1) % corners.length]!,
                color,
                InfinitePlaneGizmo3DPainter.LINE_WIDTH,
                0.0,
            );
        }
    }
}
