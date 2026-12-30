import { Math as JavaMath } from "../../../../java/lang/Math.js";
import { VSDK } from "../../common/VSDK.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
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
    @param outRef list receiving the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: TranslateGizmo | null,
        cameraRef: Camera | null,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRef === null) {
            return;
        }
        const projector = new Gizmo2DProjector(cameraRef, outRef);
        TranslateGizmo3DPainter.paint(projector, gizmoRef);
        TranslateGizmo2DPainter.addLabels(projector, gizmoRef, scalerRef);
    }

    /**
    Adds only the labels of the axes, a little beyond the tip of each one
    (yellow when the axis is highlighted), for the presentations that draw
    the gizmo in 3D (see `TranslateGizmo3DPainter`).
    @param outRef list receiving the labels
    @param gizmoRef gizmo, with its camera and transformation matrix set
    @param cameraRef camera of the viewport, with its viewport size updated
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `cameraRef`, `scalerRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: TranslateGizmo | null,
        cameraRef: Camera | null,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRef === null) {
            return;
        }
        TranslateGizmo2DPainter.addLabels(new Gizmo2DProjector(cameraRef, outRef), gizmoRef, scalerRef);
    }

    /**
    Labels of the axes, a little beyond the tip of each one (Java's private
    `paintLabels` overload).
    */
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call
    private static addLabels(
        projector: Gizmo2DProjector,
        gizmoRef: TranslateGizmo,
        scalerRef: ViewportElementScaler,
    ): void {
        const fontSize = scalerRef.scaleSize(TranslateGizmo2DPainter.BASE_LABEL_FONT_SIZE);
        const offsetX = JavaMath.round(scalerRef.scaleLength(TranslateGizmo2DPainter.BASE_LABEL_OFFSET_X));
        const offsetY = JavaMath.round(scalerRef.scaleLength(TranslateGizmo2DPainter.BASE_LABEL_OFFSET_Y));
        const things = gizmoRef.getElements();

        for (let i = 0; i < things.length && i < ReferenceFrameGizmo.NUMBER_OF_AXES; i++) {
            /// BORROW: element of `things`; valid in this function
            const rRef = things[i]!;
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const gRef = rRef.getGeometry();

            if (gRef === null) {
                continue;
            }
            let tip = 1;
            if (gRef instanceof Arrow) {
                /// BORROW: `gRef`; valid in this function
                const aRef = gRef;
                tip = (aRef.getHeadLength() + aRef.getBaseLength()) * 1.1;
            }
            const R = new Matrix4x4d().translation(rRef.getPosition()).multiply(rRef.getRotation());
            const p = projector.projectPoint(R.multiply(new Vector3Dd(0, 0, tip)));

            if (p !== null) {
                const highlighted =
                    ColorRgb.distance(TranslateGizmo2DPainter.HIGHLIGHT_COLOR, rRef.getMaterial()!.getDiffuse()) <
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
