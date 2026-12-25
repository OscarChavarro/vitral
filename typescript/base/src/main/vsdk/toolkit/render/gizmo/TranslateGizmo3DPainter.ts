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
    @param outRef receiver of the primitives
    @param gizmoRef gizmo, with its camera and transformation matrix set
    */
    /// BORROW: `outRef`, `gizmoRef`: valid during the call
    public static paint(outRef: GizmoPrimitiveSink | null, gizmoRef: TranslateGizmo | null): void {
        if (outRef === null || gizmoRef === null) {
            return;
        }
        const elements = gizmoRef.getElements3dsmax();

        //- Opaque elements -----------------------------------------------
        for (const segment of gizmoRef.getLineSegments()) {
            const strip = gizmoRef.buildLineStrip(segment);
            if (strip !== null) {
                outRef.addStrip(strip, segment.color(), 1.0);
            }
        }
        /// BORROW: element of `elements`; valid in this function
        for (const elementRef of elements) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const gRef = elementRef.getGeometry();
            if (gRef instanceof Cone) {
                TranslateGizmo3DPainter.addCone(outRef, elementRef, gRef);
            }
        }

        //- Translucent elements ------------------------------------------
        /// BORROW: element of `elements`; valid in this function
        for (const elementRef of elements) {
            /// BORROW: result of `SceneSolid.getGeometry`; valid in this function
            const gRef = elementRef.getGeometry();
            if (gRef instanceof Box) {
                outRef.addStrip(
                    GizmoSolidTessellator.buildPlaneQuad(
                        GizmoSolidTessellator.localTransform(elementRef),
                        gRef.getSize().x(),
                        gRef.getSize().y(),
                    ),
                    elementRef.getMaterial()!.getDiffuse(),
                    elementRef.getMaterial()!.getOpacity(),
                );
            }
        }
    }

    /**
    A cone whose base is at the position of the element, pointing to the
    local +Z direction of the element: its side and its darker base.
    */
    /// BORROW: `outRef`, `elementRef`, `coneRef`: valid during the call
    private static addCone(outRef: GizmoPrimitiveSink, elementRef: SimpleBody, coneRef: Cone): void {
        const radius = coneRef.getBottomRadius();
        const c = elementRef.getMaterial()!.getDiffuse();
        const local = GizmoSolidTessellator.localTransform(elementRef);
        const shade = TranslateGizmo3DPainter.CONE_BASE_SHADE;
        const dark = new ColorRgb(c.r() * shade, c.g() * shade, c.b() * shade);
        const baseFan = GizmoSolidTessellator.buildConeBaseFan(local, radius);
        const perimeter = baseFan.slice(1);

        outRef.addFanTriangles(GizmoSolidTessellator.buildConeSideFan(local, radius, coneRef.getHeight()), c, 1.0);
        outRef.addPolygon(perimeter, dark, 1.0);
    }
}
