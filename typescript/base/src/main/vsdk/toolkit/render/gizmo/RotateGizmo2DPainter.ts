import type { Camera } from "../../environment/camera/Camera.js";
import { InputGizmo } from "../../gui/gizmo/InputGizmo.js";
import { RotateGizmo } from "../../gui/gizmo/RotateGizmo.js";
import type { ViewportElementScaler } from "../../gui/viewport/ViewportElementScaler.js";
import { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";
import { Gizmo2DProjector } from "./Gizmo2DProjector.js";
import { RotateGizmo3DPainter } from "./RotateGizmo3DPainter.js";

/**
Port of `vsdk.toolkit.render.gizmo.RotateGizmo2DPainter`.

Presents a {@link RotateGizmo} as 2D primitives (see `Gizmo2DDrawList`):
the primitives of `RotateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the label with the angle of the swept arc, which the OpenGL presentations
draw too (see `paintArcLabel`).
*/
export class RotateGizmo2DPainter {
    // Size, in pixels, designed for legacy resolutions
    private static readonly BASE_ARC_LABEL_FONT_SIZE = 16;

    private constructor() {}

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: RotateGizmo | null,
        cameraRef: Camera | null,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRef === null) {
            return;
        }
        const projector = new Gizmo2DProjector(cameraRef, outRef);

        RotateGizmo3DPainter.paint(projector, gizmoRef);
        RotateGizmo2DPainter.addArcLabel(projector, gizmoRef, scalerRef);
    }

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param outRef list receiving the label
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call
    public static paintArcLabel(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: RotateGizmo | null,
        cameraRef: Camera | null,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRef === null) {
            return;
        }
        RotateGizmo2DPainter.addArcLabel(new Gizmo2DProjector(cameraRef, outRef), gizmoRef, scalerRef);
    }

    /**
    Java's private `paintArcLabel` overload.
    */
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call
    private static addArcLabel(
        projector: Gizmo2DProjector,
        gizmoRef: RotateGizmo,
        scalerRef: ViewportElementScaler,
    ): void {
        const anchor = gizmoRef.getArcLabelPosition();

        if (anchor !== null) {
            const p = projector.projectPoint(anchor);

            if (p !== null) {
                projector
                    .getGizmo2DDrawList()
                    .addOverlayLabel(
                        Math.trunc(p[0]!),
                        Math.trunc(p[1]!),
                        InputGizmo.format(gizmoRef.getArcSweepInDegrees(), RotateGizmo.ANGLE_DECIMALS) + "°",
                        gizmoRef.getArcColor(),
                        scalerRef.scaleSize(RotateGizmo2DPainter.BASE_ARC_LABEL_FONT_SIZE),
                        Gizmo2DDrawList.Alignment.CENTER,
                    );
            }
        }
    }
}
