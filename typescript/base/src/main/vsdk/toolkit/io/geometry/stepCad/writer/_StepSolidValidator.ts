import { Double } from "../../../../../../java/lang/Double.js";
import { IllegalStateException } from "../../../../../../java/lang/IllegalStateException.js";
import type { PolyhedralBoundedSolid } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidNumericPolicy } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { PolyhedralBoundedSolidValidationEngine } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";

/**
Pre-export validator. Refuses to export a solid that has not passed
`validateIntermediate`, that does not meet the minimum tetrahedral
topology, or whose signed volume is below the kernel tolerance.

The volume is computed by summing tetrahedra spanned from the
coordinate origin over a fan triangulation of every face outer loop;
its sign reflects global face orientation, only the magnitude is
checked for non-degeneracy.

This is an internal collaborator of `StepWriter`.
*/
export class _StepSolidValidator {
    private constructor() {}

    public static validate(solid: PolyhedralBoundedSolid): void {
        if (!PolyhedralBoundedSolidValidationEngine.validateIntermediate(solid, false)) {
            throw new IllegalStateException(
                "Solid did not pass validateIntermediate; refusing to " + "export a potentially non-manifold model.",
            );
        }
        if (
            solid.getVerticesList().size() < 4 ||
            solid.getEdgesList().size() < 6 ||
            solid.getPolygonsList().size() < 4
        ) {
            throw new IllegalStateException(
                "Solid has too few topological entities to form a closed " + "volume (need at least a tetrahedron).",
            );
        }
        const volume = _StepSolidValidator.computeSignedVolume(solid);
        const numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solid);
        if (Math.abs(volume) <= numericContext.bigEpsilon()) {
            throw new IllegalStateException(
                "Solid has near-zero volume (|V| = " +
                    Double.toString(Math.abs(volume)) +
                    "); refusing to export a degenerate model.",
            );
        }
    }

    private static computeSignedVolume(solid: PolyhedralBoundedSolid): number {
        let volume = 0.0;
        let i: number;
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            if (face.getBoundariesList().size() < 1) {
                continue;
            }
            const loop = face.getBoundariesList().get(0)!;
            if (loop.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            const start = loop.getBoundaryStartHalfEdge()!;
            const anchor = start.getStartingVertex().getPosition();
            let he = start.next()!;
            while (he.next() !== start) {
                const b = he.getStartingVertex().getPosition();
                const c = he.next()!.getStartingVertex().getPosition();
                volume += anchor.dotProduct(b.crossProduct(c)) / 6.0;
                he = he.next()!;
            }
        }
        return volume;
    }
}
