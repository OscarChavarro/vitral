//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import type { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";

/**
Explicit repairs of a solid. Validation
({@link PolyhedralBoundedSolidValidationEngine}) only reads: it never calls
anything here. A caller that wants a structure repaired asks for it and
gets a report of what changed.

<p>Before plan-stage11 Phase C the repair below ran inside every
validation, so validating a solid could change it.</p>
*/
export class PolyhedralBoundedSolidRepair {
    private constructor() {}

    /**
    Rebuilds the vertex-to-emanating-half-edge links required by the vertex
    node of [MANT1988].10.2.1 and used throughout the Euler operators of
    chapter [MANT1988].11: every vertex is linked to the last half-edge
    that starts at it, in face, loop and half-edge order, and vertices that
    no half-edge starts at are removed from the solid.
    @return what was wrong before the rebuild
    */
    /// BORROW: `solidRef`: valid during the call
    public static remakeEmanatingHalfEdgeReferences(
        solidRef: PolyhedralBoundedSolid,
    ): PolyhedralBoundedSolidRepair.Report {
        let relinked = 0;
        let removed = 0;
        let i: number;
        let j: number;

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vRef = solidRef.getVerticesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in this function
            const heRef = vRef.getEmanatingHalfEdge();
            if (
                heRef === null ||
                heRef.getStartingVertex() !== vRef ||
                heRef.getParentLoop() === null ||
                !heRef.getParentLoop().getHalfEdgesList().contains(heRef)
            ) {
                relinked++;
            }
            vRef.setEmanatingHalfEdge(null);
        }

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                let loopRef: _PolyhedralBoundedSolidLoop;
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
                /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge | null;
                /// BORROW: `heRef`; valid in this function
                let heStartRef: _PolyhedralBoundedSolidHalfEdge;

                loopRef = faceRef.getBoundariesList().get(j)!;
                heRef = loopRef.getBoundaryStartHalfEdge();
                if (heRef === null) {
                    continue;
                }
                heStartRef = heRef;
                do {
                    heRef!.getStartingVertex().setEmanatingHalfEdge(heRef);
                    heRef = heRef!.next();
                    if (heRef === null) {
                        break;
                    }
                } while (heRef !== heStartRef);
            }
        }

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            if (solidRef.getVerticesList().get(i)!.getEmanatingHalfEdge() === null) {
                solidRef.getVerticesList().remove(i);
                relinked--;
                removed++;
                i--;
            }
        }
        return new PolyhedralBoundedSolidRepair.Report(relinked, removed);
    }
}

export namespace PolyhedralBoundedSolidRepair {
    /** What a repair changed. */
    export class Report {
        private readonly relinkedVertices: number;
        private readonly removedVertices: number;

        /** @internal Built by PolyhedralBoundedSolidRepair only. */
        public constructor(relinkedVertices: number, removedVertices: number) {
            this.relinkedVertices = relinkedVertices;
            this.removedVertices = removedVertices;
        }

        /**
        Vertices whose emanating half-edge was missing or wrong (not
        starting at the vertex, or not a member of its loop) and was set.
        */
        public getRelinkedVertices(): number {
            return this.relinkedVertices;
        }

        /** Vertices removed because no half-edge starts at them. */
        public getRemovedVertices(): number {
            return this.removedVertices;
        }

        /** True when the repair found nothing to fix. */
        public isClean(): boolean {
            return this.relinkedVertices === 0 && this.removedVertices === 0;
        }

        public toString(): string {
            return (
                "Report{relinkedVertices=" + this.relinkedVertices + ", removedVertices=" + this.removedVertices + "}"
            );
        }
    }
}
