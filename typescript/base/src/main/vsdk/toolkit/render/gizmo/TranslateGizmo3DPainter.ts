import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Box } from "../../environment/geometry/volume/Box.js";
import { Cone } from "../../environment/geometry/volume/Cone.js";
import type { SimpleBody } from "../../environment/scene/SimpleBody.js";
import { GizmoSolidTessellator } from "../../gui/gizmo/GizmoSolidTessellator.js";
import type { TranslateGizmo } from "../../gui/gizmo/TranslateGizmo.js";
import type { GizmoPrimitiveSink } from "./GizmoPrimitiveSink.js";

/**
Port of `vsdk.toolkit.render.gizmo.TranslateGizmo3DPainter`.

Builds the world space primitives of a {@link TranslateGizmo} (see
`GizmoPrimitiveSink`), shared by its OpenGL and 2D presentations:

- The lines of the axes and of the plane handles, as triangle strips facing
  the camera, so they have the width given by `TranslateGizmo.getLineWidth`.
- The heads of the axes, as cones (see `GizmoSolidTessellator`) with a
  darker base.
- The plane handle selected, as a translucent quad.
*/
export class TranslateGizmo3DPainter {
    /// Factor of the color of a cone that gives the color of its base
    public static readonly CONE_BASE_SHADE = 0.5;

    private constructor() {}

    /**
    @param out receiver of the primitives
    @param gizmo gizmo, with its camera and transformation matrix set
    */
    public static paint(out: GizmoPrimitiveSink | null, gizmo: TranslateGizmo | null): void {
        if (out === null || gizmo === null) {
            return;
        }
        const elements = gizmo.getElements3dsmax();

        //- Opaque elements -----------------------------------------------
        for (const segment of gizmo.getLineSegments()) {
            const strip = gizmo.buildLineStrip(segment);
            if (strip !== null) {
                out.addStrip(strip, segment.color(), 1.0);
            }
        }
        for (const element of elements) {
            const g = element.getGeometry();
            if (g instanceof Cone) {
                TranslateGizmo3DPainter.addCone(out, element, g);
            }
        }

        //- Translucent elements ------------------------------------------
        for (const element of elements) {
            const g = element.getGeometry();
            if (g instanceof Box) {
                out.addStrip(
                    GizmoSolidTessellator.buildPlaneQuad(
                        GizmoSolidTessellator.localTransform(element),
                        g.getSize().x(),
                        g.getSize().y(),
                    ),
                    element.getMaterial()!.getDiffuse(),
                    element.getMaterial()!.getOpacity(),
                );
            }
        }
    }

    /**
    A cone whose base is at the position of the element, pointing to the
    local +Z direction of the element: its side and its darker base.
    */
    private static addCone(out: GizmoPrimitiveSink, element: SimpleBody, cone: Cone): void {
        const radius = cone.getBottomRadius();
        const c = element.getMaterial()!.getDiffuse();
        const local = GizmoSolidTessellator.localTransform(element);
        const shade = TranslateGizmo3DPainter.CONE_BASE_SHADE;
        const dark = new ColorRgb(c.r() * shade, c.g() * shade, c.b() * shade);
        const baseFan = GizmoSolidTessellator.buildConeBaseFan(local, radius);
        const perimeter = baseFan.slice(1);

        out.addFanTriangles(GizmoSolidTessellator.buildConeSideFan(local, radius, cone.getHeight()), c, 1.0);
        out.addPolygon(perimeter, dark, 1.0);
    }
}
