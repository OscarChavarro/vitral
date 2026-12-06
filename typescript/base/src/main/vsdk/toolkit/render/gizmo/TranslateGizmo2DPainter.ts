import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { VSDK } from "../../common/VSDK.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../common/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { Arrow } from "../../environment/geometry/volume/Arrow.js";
import { ReferenceFrameGizmo } from "../../gui/gizmo/ReferenceFrameGizmo.js";
import type { TranslateGizmo } from "../../gui/gizmo/TranslateGizmo.js";
import type { ViewportElementScaler } from "../../gui/viewport/ViewportElementScaler.js";
import { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";
import { Gizmo2DProjector } from "./Gizmo2DProjector.js";
import { TranslateGizmo3DPainter } from "./TranslateGizmo3DPainter.js";

/**
Port of `vsdk.toolkit.render.gizmo.TranslateGizmo2DPainter`.

Presents a {@link TranslateGizmo} as 2D primitives (see `Gizmo2DDrawList`):
the primitives of `TranslateGizmo3DPainter`, the same the OpenGL renderers
draw, projected to the pixels of the viewport (see `Gizmo2DProjector`), plus
the labels of the axes next to their tips, which the OpenGL presentations
draw too (see `paintLabels`).
*/
export class TranslateGizmo2DPainter {
    private static readonly HIGHLIGHT_COLOR = new ColorRgb(1, 1, 0);
    // Sizes, in pixels, designed for legacy resolutions
    private static readonly BASE_LABEL_FONT_SIZE = 14;
    private static readonly BASE_LABEL_OFFSET_X = -3;
    private static readonly BASE_LABEL_OFFSET_Y = 12;
    private static readonly AXES = new ReferenceFrameGizmo();

    private constructor() {}

    /**
    @param out list receiving the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static paint(
        out: Gizmo2DDrawList | null,
        gizmo: TranslateGizmo | null,
        camera: Camera | null,
        scaler: ViewportElementScaler,
    ): void {
        if (out === null || gizmo === null || camera === null) {
            return;
        }
        const projector = new Gizmo2DProjector(camera, out);
        TranslateGizmo3DPainter.paint(projector, gizmo);
        TranslateGizmo2DPainter.addLabels(projector, gizmo, scaler);
    }

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param out list receiving the labels
    @param gizmo gizmo, with its camera and transformation matrix set
    @param camera camera of the viewport, with its viewport size updated
    @param scaler sizes of the elements for the resolution of the screen
    */
    public static paintLabels(
        out: Gizmo2DDrawList | null,
        gizmo: TranslateGizmo | null,
        camera: Camera | null,
        scaler: ViewportElementScaler,
    ): void {
        if (out === null || gizmo === null || camera === null) {
            return;
        }
        TranslateGizmo2DPainter.addLabels(new Gizmo2DProjector(camera, out), gizmo, scaler);
    }

    /**
    Labels of the axes, a little beyond the tip of each one (Java's private
    `paintLabels` overload).
    */
    private static addLabels(projector: Gizmo2DProjector, gizmo: TranslateGizmo, scaler: ViewportElementScaler): void {
        const fontSize = scaler.scaleSize(TranslateGizmo2DPainter.BASE_LABEL_FONT_SIZE);
        const offsetX = JavaMath.round(scaler.scaleLength(TranslateGizmo2DPainter.BASE_LABEL_OFFSET_X));
        const offsetY = JavaMath.round(scaler.scaleLength(TranslateGizmo2DPainter.BASE_LABEL_OFFSET_Y));
        const things = gizmo.getElements();

        for (let i = 0; i < things.length && i < ReferenceFrameGizmo.NUMBER_OF_AXES; i++) {
            const r = things[i]!;
            const g = r.getGeometry();

            if (g === null) {
                continue;
            }
            let tip = 1;
            if (g instanceof Arrow) {
                const a = g;
                tip = (a.getHeadLength() + a.getBaseLength()) * 1.1;
            }
            const R = new Matrix4x4d().translation(r.getPosition()).multiply(r.getRotation());
            const p = projector.projectPoint(R.multiply(new Vector3Dd(0, 0, tip)));

            if (p !== null) {
                const highlighted =
                    ColorRgb.distance(TranslateGizmo2DPainter.HIGHLIGHT_COLOR, r.getMaterial()!.getDiffuse()) <
                    VSDK.EPSILON;
                projector
                    .getGizmo2DDrawList()
                    .addOverlayLabel(
                        Math.trunc(p[0]!) + offsetX,
                        Math.trunc(p[1]!) + offsetY,
                        TranslateGizmo2DPainter.AXES.getAxisLabel(i),
                        highlighted
                            ? TranslateGizmo2DPainter.HIGHLIGHT_COLOR
                            : TranslateGizmo2DPainter.AXES.getAxisColor(i),
                        fontSize,
                        Gizmo2DDrawList.Alignment.LOWER_LEFT,
                    );
            }
        }
    }
}
