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
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera, transformation matrix and scale set
    @param camera camera of the viewport, with its viewport size updated
    */
    public static paint(out: Gizmo2DDrawList | null, gizmo: ScaleGizmo | null, camera: Camera | null): void {
        if (out === null || gizmo === null || camera === null) {
            return;
        }
        const projector = new Gizmo2DProjector(camera, out);

        ScaleGizmo3DPainter.paint(projector, gizmo);
    }
}
