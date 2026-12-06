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
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera, transformation matrix and scale set
    */
    public static paint(out: GizmoPrimitiveSink | null, gizmo: ScaleGizmo | null): void {
        if (out === null || gizmo === null) {
            return;
        }
        for (const element of gizmo.getElements()) {
            const g = element.getGeometry();
            const local = GizmoSolidTessellator.localTransform(element);

            if (g instanceof Cone) {
                // A shaft: a cylinder (equal base and top radius) from the
                // local origin of the element, along its local +Z
                out.addStrip(
                    GizmoSolidTessellator.buildShaftStrip(local, g.getBottomRadius(), g.getTopRadius(), g.getHeight()),
                    element.getMaterial()!.getDiffuse(),
                    1.0,
                );
            } else if (g instanceof Box) {
                for (const face of GizmoSolidTessellator.buildBoxFaceStrips(local, g.getSize())) {
                    out.addStrip(face, element.getMaterial()!.getDiffuse(), 1.0);
                }
            }
        }
        for (const segment of gizmo.buildContourSegments()) {
            out.addSegment(
                segment.start(),
                segment.end(),
                segment.color(),
                gizmo.getLineWidth(),
                ScaleGizmo3DPainter.CONTOUR_DEPTH_BIAS,
            );
        }

        //- Interior of the handle selected, translucent over everything --
        for (const group of ScaleGizmo.BAND_GROUPS) {
            if (gizmo.isBandHighlighted(group)) {
                out.addStrip(
                    gizmo.buildBandQuad(group),
                    ScaleGizmo.HANDLE_FILL_COLOR,
                    ScaleGizmo3DPainter.HANDLE_OPACITY,
                );
            }
        }
        if (gizmo.isUniformHighlighted()) {
            out.addTriangles(
                gizmo.buildUniformTriangles(),
                ScaleGizmo.HANDLE_FILL_COLOR,
                ScaleGizmo3DPainter.HANDLE_OPACITY,
            );
        }
    }
}
