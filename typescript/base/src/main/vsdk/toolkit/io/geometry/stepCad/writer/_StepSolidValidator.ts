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

    /// BORROW: `solidRef`: valid during the call
    public static validate(solidRef: PolyhedralBoundedSolid): void {
        if (!PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false)) {
            throw new IllegalStateException(
                "Solid did not pass validateIntermediate; refusing to " + "export a potentially non-manifold model.",
            );
        }
        if (
            solidRef.getVerticesList().size() < 4 ||
            solidRef.getEdgesList().size() < 6 ||
            solidRef.getPolygonsList().size() < 4
        ) {
            throw new IllegalStateException(
                "Solid has too few topological entities to form a closed " + "volume (need at least a tetrahedron).",
            );
        }
        const volume = _StepSolidValidator.computeSignedVolume(solidRef);
        const numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        if (Math.abs(volume) <= numericContext.bigEpsilon()) {
            throw new IllegalStateException(
                "Solid has near-zero volume (|V| = " +
                    Double.toString(Math.abs(volume)) +
                    "); refusing to export a degenerate model.",
            );
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private static computeSignedVolume(solidRef: PolyhedralBoundedSolid): number {
        let volume = 0.0;
        let i: number;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            if (faceRef.getBoundariesList().size() < 1) {
                continue;
            }
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(0)!;
            if (loopRef.getBoundaryStartHalfEdge() === null) {
                continue;
            }
            /// ARENA: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
            const startRef = loopRef.getBoundaryStartHalfEdge()!;
            const anchor = startRef.getStartingVertex().getPosition();
            /// ARENA: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
            let heRef = startRef.next()!;
            while (heRef.next() !== startRef) {
                const b = heRef.getStartingVertex().getPosition();
                const c = heRef.next()!.getStartingVertex().getPosition();
                volume += anchor.dotProduct(b.crossProduct(c)) / 6.0;
                heRef = heRef.next()!;
            }
        }
        return volume;
    }
}
