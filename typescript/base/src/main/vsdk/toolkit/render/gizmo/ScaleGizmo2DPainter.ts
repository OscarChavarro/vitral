import type { Camera } from "../../environment/camera/Camera.js";
import type { ScaleGizmo } from "../../gui/gizmo/ScaleGizmo.js";
import type { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";
import { Gizmo2DProjector } from "./Gizmo2DProjector.js";
import { ScaleGizmo3DPainter } from "./ScaleGizmo3DPainter.js";

/**
Port of `vsdk.toolkit.render.gizmo.ScaleGizmo2DPainter`.

Presents a {@link ScaleGizmo} as 2D primitives (see `Gizmo2DDrawList`): the
primitives of `ScaleGizmo3DPainter`, the same the OpenGL renderers draw,
projected to the pixels of the viewport (see `Gizmo2DProjector`).
*/
export class ScaleGizmo2DPainter {
    private constructor() {}

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera, transformation matrix and scale set
    @param cameraRef camera of the viewport, with its viewport size updated
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `cameraRef`: valid during the call
    public static paint(outRef: Gizmo2DDrawList | null, gizmoRef: ScaleGizmo | null, cameraRef: Camera | null): void {
        if (outRef === null || gizmoRef === null || cameraRef === null) {
            return;
        }
        const projector = new Gizmo2DProjector(cameraRef, outRef);

        ScaleGizmo3DPainter.paint(projector, gizmoRef);
    }
}
