import { Box } from "../../environment/geometry/volume/Box.js";
import { Cone } from "../../environment/geometry/volume/Cone.js";
import { GizmoSolidTessellator } from "../../gui/gizmo/GizmoSolidTessellator.js";
import { ScaleGizmo } from "../../gui/gizmo/ScaleGizmo.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.ScaleGizmo3DPainter`.

Builds the world space primitives of a {@link ScaleGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations: the
shafts of the axes and the cubes at their tips (solid), the contour of the
flat handles (lines, each half edge with the color the gizmo gives it) and
the translucent interior of the handle selected.
*/
export class ScaleGizmo3DPainter {
    /// Opacity of the interior of the flat handle currently selected
    public static readonly HANDLE_OPACITY = 0.55;

    /// Depth bias (towards the viewer) of the contour of the flat handles,
    /// so the translucent interior of a selected handle does not z-fight
    /// with its own outline
    public static readonly CONTOUR_DEPTH_BIAS = -0.0002;

    private constructor() {}

    /**
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera, transformation matrix and scale set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call
    public static paint(outRef: GizmoPrimitiveSink | null, gizmoRef: ScaleGizmo | null): void {
        if (outRef === null || gizmoRef === null) {
            return;
        }
        /// BORROW: element of `gizmoRef.getElements()`; valid in this function
        for (const elementRef of gizmoRef.getElements()) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const gRef = elementRef.getGeometry();
            const local = GizmoSolidTessellator.localTransform(elementRef);

            if (gRef instanceof Cone) {
                // A shaft: a cylinder (equal base and top radius) from the
                // local origin of the element, along its local +Z
                outRef.addStrip(
                    GizmoSolidTessellator.buildShaftStrip(
                        local,
                        gRef.getBottomRadius(),
                        gRef.getTopRadius(),
                        gRef.getHeight(),
                    ),
                    elementRef.getMaterial()!.getDiffuse(),
                    1.0,
                );
            } else if (gRef instanceof Box) {
                for (const face of GizmoSolidTessellator.buildBoxFaceStrips(local, gRef.getSize())) {
                    outRef.addStrip(face, elementRef.getMaterial()!.getDiffuse(), 1.0);
                }
            }
        }
        for (const segment of gizmoRef.buildContourSegments()) {
            outRef.addSegment(
                segment.start(),
                segment.end(),
                segment.color(),
                gizmoRef.getLineWidth(),
                ScaleGizmo3DPainter.CONTOUR_DEPTH_BIAS,
            );
        }

        //- Interior of the handle selected, translucent over everything --
        for (const group of ScaleGizmo.BAND_GROUPS) {
            if (gizmoRef.isBandHighlighted(group)) {
                outRef.addStrip(
                    gizmoRef.buildBandQuad(group),
                    ScaleGizmo.HANDLE_FILL_COLOR,
                    ScaleGizmo3DPainter.HANDLE_OPACITY,
                );
            }
        }
        if (gizmoRef.isUniformHighlighted()) {
            outRef.addTriangles(
                gizmoRef.buildUniformTriangles(),
                ScaleGizmo.HANDLE_FILL_COLOR,
                ScaleGizmo3DPainter.HANDLE_OPACITY,
            );
        }
    }
}
