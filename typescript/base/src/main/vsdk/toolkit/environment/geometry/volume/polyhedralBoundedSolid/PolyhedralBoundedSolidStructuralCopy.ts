//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

import { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { _PolyhedralBoundedSolidEdge } from "./nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";

/**
Structural copy of a half-edge solid, in the spirit of the copy routine
from [MANT1988] Sec. 15.8 ("scopy"): every vertex, edge, face, loop and
half-edge is duplicated and all the cross references are remapped to the
duplicates, keeping identifiers, list order and loop start half-edges.

<p>Unlike a serialization round trip it allocates no byte buffers and uses no
recursion, so its cost is linear in the size of the boundary and it cannot
overflow the stack on large models.</p>
 */
export class PolyhedralBoundedSolidStructuralCopy {
    private constructor() {}

    /**
    Returns an independent copy of {@code source}; {@code null} for
    {@code null}. The copy shares no node and no position vector with the
    source. Half-edges without a parent edge (loops of a single vertex, as
    left by mvfs or lkemr) are copied as they are.
    */
    /// BORROW: `sourceRef`: valid during the call
    /// OWN (return): new solid; the caller owns it
    public static copy(sourceRef: PolyhedralBoundedSolid): PolyhedralBoundedSolid;
    /// BORROW: `sourceRef`: valid during the call
    /// OWN (return): new solid; the caller owns it
    public static copy(sourceRef: PolyhedralBoundedSolid | null): PolyhedralBoundedSolid | null;
    public static copy(sourceRef: PolyhedralBoundedSolid | null): PolyhedralBoundedSolid | null {
        /// OWN: returned to the caller
        let target: PolyhedralBoundedSolid;
        let vertices: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidVertex>;
        let edges: Map<_PolyhedralBoundedSolidEdge, _PolyhedralBoundedSolidEdge>;
        let halfEdges: Map<_PolyhedralBoundedSolidHalfEdge, _PolyhedralBoundedSolidHalfEdge>;
        let i: number;
        let j: number;
        let k: number;

        if (sourceRef === null) {
            return null;
        }

        target = new PolyhedralBoundedSolid();
        vertices = new Map();
        edges = new Map();
        halfEdges = new Map();

        for (i = 0; i < sourceRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vRef = sourceRef.getVerticesList().get(i)!;
            /// OWN: handed to list `vertices`
            const c = new _PolyhedralBoundedSolidVertex(target, vRef.getPosition(), vRef.getId());
            c.setDebugColor(vRef.getDebugColor());
            vertices.set(vRef, c);
        }
        for (i = 0; i < sourceRef.getEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const eRef = sourceRef.getEdgesList().get(i)!;
            /// OWN: handed to list `edges`
            const c = new _PolyhedralBoundedSolidEdge(target);
            c.setId(eRef.getId());
            c.setDebugColor(eRef.getDebugColor());
            edges.set(eRef, c);
        }
        for (i = 0; i < sourceRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const fRef = sourceRef.getPolygonsList().get(i)!;
            /// OWN: released at the end of this function
            const cf = new _PolyhedralBoundedSolidFace(target, fRef.getId());
            for (j = 0; j < fRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const lRef = fRef.getBoundariesList().get(j)!;
                /// OWN: released at the end of this function
                const cl = new _PolyhedralBoundedSolidLoop(cf);
                for (k = 0; k < lRef.getHalfEdgesList().size(); k++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const heRef = lRef.getHalfEdgesList().get(k)!;
                    /// OWN: handed to list `halfEdges`
                    const ch = new _PolyhedralBoundedSolidHalfEdge(
                        PolyhedralBoundedSolidStructuralCopy.mapVertex(vertices, target, heRef.getStartingVertex())!,
                        cl,
                        target,
                    );
                    ch.setId(heRef.getId());
                    ch.setParentEdge(
                        heRef.getParentEdge() === null
                            ? null
                            : PolyhedralBoundedSolidStructuralCopy.mapEdge(edges, target, heRef.getParentEdge()!),
                    );
                    cl.getHalfEdgesList().add(ch);
                    halfEdges.set(heRef, ch);
                }
                cl.setBoundaryStartHalfEdge(
                    lRef.getBoundaryStartHalfEdge() === null
                        ? null
                        : (halfEdges.get(lRef.getBoundaryStartHalfEdge()!) ?? null),
                );
            }
        }
        for (const [key, value] of edges) {
            value.setRightHalf(key.getRightHalf() === null ? null : (halfEdges.get(key.getRightHalf()!) ?? null));
            value.setLeftHalf(key.getLeftHalf() === null ? null : (halfEdges.get(key.getLeftHalf()!) ?? null));
        }
        for (const [key, value] of vertices) {
            value.setEmanatingHalfEdge(
                key.getEmanatingHalfEdge() === null ? null : (halfEdges.get(key.getEmanatingHalfEdge()!) ?? null),
            );
        }
        target.setMaxVertexId(sourceRef.getMaxVertexId());
        target.setMaxFaceId(sourceRef.getMaxFaceId());
        target.setValidationState(sourceRef.isValid());
        return target;
    }

    /** A vertex referenced by a loop but missing from the vertex list. */
    /// ARENA: `vRef`: vertex of the source solid; released with it
    /// BORROW: `targetRef`: valid during the call
    /// ARENA (return): vertex of the `verticesList` of the copy; released with it
    private static mapVertex(
        vertices: Map<_PolyhedralBoundedSolidVertex, _PolyhedralBoundedSolidVertex>,
        targetRef: PolyhedralBoundedSolid,
        vRef: _PolyhedralBoundedSolidVertex | null,
    ): _PolyhedralBoundedSolidVertex | null {
        /// OWN: handed to list `vertices`, returned to the caller
        let c = vRef === null ? null : (vertices.get(vRef) ?? null);
        if (c === null && vRef !== null) {
            c = new _PolyhedralBoundedSolidVertex(targetRef, vRef.getPosition(), vRef.getId());
            vertices.set(vRef, c);
        }
        return c;
    }

    /** An edge referenced by a half-edge but missing from the edge list. */
    /// ARENA: `eRef`: edge of the source solid; released with it
    /// BORROW: `targetRef`: valid during the call
    /// ARENA (return): edge of the `edgesList` of the copy; released with it
    private static mapEdge(
        edges: Map<_PolyhedralBoundedSolidEdge, _PolyhedralBoundedSolidEdge>,
        targetRef: PolyhedralBoundedSolid,
        eRef: _PolyhedralBoundedSolidEdge,
    ): _PolyhedralBoundedSolidEdge {
        /// OWN: handed to list `edges`, returned to the caller
        let c = edges.get(eRef) ?? null;
        if (c === null) {
            c = new _PolyhedralBoundedSolidEdge(targetRef);
            c.setId(eRef.getId());
            edges.set(eRef, c);
        }
        return c;
    }
}
