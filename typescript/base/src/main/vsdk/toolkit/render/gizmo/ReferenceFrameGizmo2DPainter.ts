import { Matrix4x4d } from "../../mathCore/linealAlgebra/Matrix4x4d.js";
import { ReferenceFrameGizmo } from "../../gui/gizmo/ReferenceFrameGizmo.js";
import type { ViewportElementScaler } from "../../gui/viewport/ViewportElementScaler.js";
import { Gizmo2DDrawList } from "./Gizmo2DDrawList.js";
import { Gizmo2DProjector } from "./Gizmo2DProjector.js";
import { ReferenceFrameGizmo3DPainter } from "./ReferenceFrameGizmo3DPainter.js";

/**
Port of `vsdk.toolkit.render.gizmo.ReferenceFrameGizmo2DPainter`.

Presents a {@link ReferenceFrameGizmo} as 2D primitives (see
`Gizmo2DDrawList`) at the lower left corner of a viewport: the axes of
`ReferenceFrameGizmo3DPainter`, the same the OpenGL renderers draw, and the
label of each axis, with its color, at its end (which the OpenGL
presentations draw too, see `paintLabels`).
*/
export class ReferenceFrameGizmo2DPainter {
    // Size, in pixels, designed for legacy resolutions; a bit smaller than
    // the titles of the viewports
    private static readonly BASE_LABEL_FONT_SIZE = 12;

    private constructor() {}

    /**
    @param gizmoRef gizmo to present
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @return the matrix that takes the canonical space of the gizmo to the
    clip space of the viewport, so the square `[-1, 1]` in X and Y covers the
    area of the gizmo, at the lower left corner of the viewport
    */
    /// BORROW: `gizmoRef`: valid during the call
    public static calculateAreaProjection(
        gizmoRef: ReferenceFrameGizmo,
        viewportWidth: number,
        viewportHeight: number,
    ): Matrix4x4d {
        const sx = gizmoRef.getSizeInPixels() / viewportWidth;
        const sy = gizmoRef.getSizeInPixels() / viewportHeight;

        return Matrix4x4d.identityMatrix()
            .withVal(0, 0, sx)
            .withVal(0, 3, sx - 1.0)
            .withVal(1, 1, sy)
            .withVal(1, 3, sy - 1.0);
    }

    /**
    @param outRef list receiving the primitives
    @param gizmoRef gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param viewportWidth width of the viewport, in pixels
    @param viewportHeight height of the viewport, in pixels
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`: kept in attribute `gizmo2DDrawListRef`
    /// BORROW: `gizmoRef`, `scalerRef`: valid during the call
    public static paint(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: ReferenceFrameGizmo | null,
        cameraRotation: Matrix4x4d | null,
        viewportWidth: number,
        viewportHeight: number,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRotation === null) {
            return;
        }
        ReferenceFrameGizmo3DPainter.paint(
            new Gizmo2DProjector(
                ReferenceFrameGizmo2DPainter.calculateAreaProjection(gizmoRef, viewportWidth, viewportHeight),
                viewportWidth,
                viewportHeight,
                outRef,
            ),
            gizmoRef,
            cameraRotation,
        );
        ReferenceFrameGizmo2DPainter.paintLabels(outRef, gizmoRef, cameraRotation, viewportHeight, scalerRef);
    }

    /**
    Adds only the labels of the axes, with their lower left corner at the
    end of each axis.
    @param outRef list receiving the labels
    @param gizmoRef gizmo to present
    @param cameraRotation rotation of the camera that views the gizmo, as
    given by `Camera.getRotation()`
    @param viewportHeight height of the viewport, in pixels
    @param scalerRef sizes of the elements for the resolution of the screen
    */
    /// BORROW: `outRef`, `gizmoRef`, `scalerRef`: valid during the call
    public static paintLabels(
        outRef: Gizmo2DDrawList | null,
        gizmoRef: ReferenceFrameGizmo | null,
        cameraRotation: Matrix4x4d | null,
        viewportHeight: number,
        scalerRef: ViewportElementScaler,
    ): void {
        if (outRef === null || gizmoRef === null || cameraRotation === null || !gizmoRef.isVisible()) {
            return;
        }
        const orientation = gizmoRef.estimateOrientation(cameraRotation);
        const size = gizmoRef.getSizeInPixels();
        const fontSize = scalerRef.scaleSize(ReferenceFrameGizmo2DPainter.BASE_LABEL_FONT_SIZE);

        for (let axis = 0; axis < ReferenceFrameGizmo.NUMBER_OF_AXES; axis++) {
            const p = orientation.multiply(gizmoRef.getLabelPosition(axis));
            // Canonical space [-1, 1] covers the area of the gizmo
            outRef.addOverlayLabel(
                ((p.x() + 1) * size) / 2,
                viewportHeight - ((p.y() + 1) * size) / 2,
                gizmoRef.getAxisLabel(axis),
                gizmoRef.getAxisColor(axis),
                fontSize,
                Gizmo2DDrawList.Alignment.LOWER_LEFT,
            );
        }
    }
}
