//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import type { StringBuilder } from "../../../../../../java/lang/StringBuilder.js";
import { VSDK } from "../../../../common/VSDK.js";
import { Logger } from "../../../../common/logging/Logger.js";
import type { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidEdge } from "./nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import type { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";

/**
Topological validation helpers for the half-edge representation described in
[MANT1988].10.2.1 and [MANT1988].10.2.2.
*/
export class _PolyhedralBoundedSolidTopologicalValidator {
    private constructor() {}

    /**
    Checks the fundamental half-edge consistency expected from the graph and
    identification structure described in [MANT1988].10.2.1 and
    [MANT1988].10.2.2.
    */
    /// BORROW: `solidRef`: valid during the call
    public static validateTopologicalIntegrity(solidRef: PolyhedralBoundedSolid): boolean {
        let i: number;
        let j: number;
        let k: number;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let eRef: _PolyhedralBoundedSolidEdge;
        /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this function
        let h1Ref: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this function
        let h2Ref: _PolyhedralBoundedSolidHalfEdge | null;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let fRef: _PolyhedralBoundedSolidFace;
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        let lRef: _PolyhedralBoundedSolidLoop;

        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            eRef = solidRef.getEdgesList().get(i)!;
            h1Ref = eRef.getRightHalf();
            h2Ref = eRef.getLeftHalf();
            if (h1Ref === null || h2Ref === null) {
                Logger.reportMessage(
                    solidRef,
                    VSDK.WARNING,
                    "validateTopologicalIntegrity",
                    "Edge with null halfedge!",
                );
                return false;
            }
            if (
                h1Ref.getParentLoop().getParentFace().getParentSolid() !==
                h2Ref.getParentLoop().getParentFace().getParentSolid()
            ) {
                Logger.reportMessage(
                    solidRef,
                    VSDK.WARNING,
                    "validateTopologicalIntegrity",
                    "Edge belonging to two different solids!",
                );
                return false;
            }
        }

        const edgeCount = new Int32Array(solidRef.getEdgesList().size());
        for (i = 0; i < edgeCount.length; i++) {
            edgeCount[i] = 0;
        }

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            fRef = solidRef.getPolygonsList().get(i)!;
            for (j = 0; j < fRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`, result of
                /// `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
                let heRef: _PolyhedralBoundedSolidHalfEdge | null;
                lRef = fRef.getBoundariesList().get(j)!;

                heRef = lRef.getBoundaryStartHalfEdge();
                if (heRef === null) {
                    Logger.reportMessage(
                        solidRef,
                        VSDK.WARNING,
                        "validateTopologicalIntegrity",
                        "Loop without starting halfedge\n" + "Offending solid:\n" + solidRef.toString(),
                    );
                    return false;
                }
                /// BORROW: `heRef`; valid in this function
                const heStartRef = heRef;
                do {
                    heRef = heRef!.next();
                    if (heRef === null) {
                        Logger.reportMessage(
                            solidRef,
                            VSDK.WARNING,
                            "validateTopologicalIntegrity",
                            "Not closed loop!",
                        );
                        return false;
                    }

                    for (k = 0; k < edgeCount.length; k++) {
                        if (heRef.getParentEdge() === solidRef.getEdgesList().get(k)) {
                            edgeCount[k]!++;
                            break;
                        }
                    }
                } while (heRef !== heStartRef);
            }
        }

        for (i = 0; i < edgeCount.length; i++) {
            if (edgeCount[i] !== 2) {
                Logger.reportMessage(
                    solidRef,
                    VSDK.WARNING,
                    "validateTopologicalIntegrity",
                    "Edges with different halfedges than 2!",
                );
                return false;
            }
        }

        return true;
    }

    /**
    Back-pointer invariants of the half-edge structure ([MANT1988] Sec.
    10.2; Fable5.2Analysis.md Stage B step 3):
    - every loop's `boundaryStartHalfEdge` is a member of the loop, and every
      member half-edge names that loop as `parentLoop`;
    - every vertex has a non-null emanating half-edge that starts at the
      vertex and is a member of its loop (for the lone vertex of an empty
      loop, that is the loop's edge-less half-edge).
    Validation never repairs them: see
    {@link PolyhedralBoundedSolidRepair#remakeEmanatingHalfEdgeReferences}.
    @return true when all hold; violations are appended to `msgRef`.
    */
    /// BORROW: `solidRef`, `msgRef`: valid during the call
    public static validateBackPointers(solidRef: PolyhedralBoundedSolid, msgRef: StringBuilder): boolean {
        let ok = true;
        let i: number;
        let j: number;
        let k: number;

        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            for (j = 0; j < faceRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const loopRef = faceRef.getBoundariesList().get(j)!;
                if (
                    loopRef.getBoundaryStartHalfEdge() === null ||
                    !loopRef.getHalfEdgesList().contains(loopRef.getBoundaryStartHalfEdge()!)
                ) {
                    msgRef
                        .append("  - Face [")
                        .append(String(faceRef.getId()))
                        .append("] has a loop whose start half-edge is not")
                        .append(" a member of the loop.\n");
                    ok = false;
                }
                for (k = 0; k < loopRef.getHalfEdgesList().size(); k++) {
                    if (loopRef.getHalfEdgesList().get(k)!.getParentLoop() !== loopRef) {
                        msgRef
                            .append("  - Face [")
                            .append(String(faceRef.getId()))
                            .append("] has a half-edge whose parent loop")
                            .append(" is another loop.\n");
                        ok = false;
                        break;
                    }
                }
            }
        }

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vRef: _PolyhedralBoundedSolidVertex = solidRef.getVerticesList().get(i)!;
            /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in this function
            const heRef: _PolyhedralBoundedSolidHalfEdge | null = vRef.getEmanatingHalfEdge();
            if (heRef === null) {
                msgRef.append("  - Vertex [").append(String(vRef.getId())).append("] has no emanating half-edge.\n");
                ok = false;
            } else if (heRef.getStartingVertex() !== vRef) {
                msgRef
                    .append("  - Vertex [")
                    .append(String(vRef.getId()))
                    .append("] emanating half-edge starts at another")
                    .append(" vertex.\n");
                ok = false;
            } else if (heRef.getParentLoop() === null || !heRef.getParentLoop().getHalfEdgesList().contains(heRef)) {
                msgRef
                    .append("  - Vertex [")
                    .append(String(vRef.getId()))
                    .append("] emanating half-edge is not a member of its")
                    .append(" loop.\n");
                ok = false;
            }
        }
        return ok;
    }
}
