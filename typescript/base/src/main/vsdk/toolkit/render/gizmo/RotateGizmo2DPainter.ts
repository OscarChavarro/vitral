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
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static paint(
        out: Gizmo2DDrawList | null,
        gizmo: RotateGizmo | null,
        camera: Camera | null,
        scaler: ViewportElementScaler,
    ): void {
        if (out === null || gizmo === null || camera === null) {
            return;
        }
        const projector = new Gizmo2DProjector(camera, out);

        RotateGizmo3DPainter.paint(projector, gizmo);
        RotateGizmo2DPainter.addArcLabel(projector, gizmo, scaler);
    }

    /**
    Adds only the label with the angle of the swept arc (if the gizmo shows
    one), centered at the middle of the arc and with its color, for the
    presentations that draw the gizmo in 3D (see `RotateGizmo3DPainter`).
    @param out list receiving the label
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static paintArcLabel(
        out: Gizmo2DDrawList | null,
        gizmo: RotateGizmo | null,
        camera: Camera | null,
        scaler: ViewportElementScaler,
    ): void {
        if (out === null || gizmo === null || camera === null) {
            return;
        }
        RotateGizmo2DPainter.addArcLabel(new Gizmo2DProjector(camera, out), gizmo, scaler);
    }

    /**
    Java's private `paintArcLabel` overload.
    */
    private static addArcLabel(projector: Gizmo2DProjector, gizmo: RotateGizmo, scaler: ViewportElementScaler): void {
        const anchor = gizmo.getArcLabelPosition();

        if (anchor !== null) {
            const p = projector.projectPoint(anchor);

            if (p !== null) {
                projector
                    .getGizmo2DDrawList()
                    .addOverlayLabel(
                        Math.trunc(p[0]!),
                        Math.trunc(p[1]!),
                        InputGizmo.format(gizmo.getArcSweepInDegrees(), RotateGizmo.ANGLE_DECIMALS) + "°",
                        gizmo.getArcColor(),
                        scaler.scaleSize(RotateGizmo2DPainter.BASE_ARC_LABEL_FONT_SIZE),
                        Gizmo2DDrawList.Alignment.CENTER,
                    );
            }
        }
    }
}
