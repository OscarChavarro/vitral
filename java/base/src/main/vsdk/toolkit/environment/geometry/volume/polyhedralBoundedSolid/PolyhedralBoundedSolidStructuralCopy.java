//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.IdentityHashMap;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Structural copy of a half-edge solid, in the spirit of the copy routine
from [MANT1988] Sec. 15.8 ("scopy"): every vertex, edge, face, loop and
half-edge is duplicated and all the cross references are remapped to the
duplicates, keeping identifiers, list order and loop start half-edges.

<p>Unlike a serialization round trip it allocates no byte buffers and uses no
recursion, so its cost is linear in the size of the boundary and it cannot
overflow the stack on large models.</p>
 */
public final class PolyhedralBoundedSolidStructuralCopy
{
    private PolyhedralBoundedSolidStructuralCopy()
    {
    }

    /**
    Returns an independent copy of {@code sourceRef}; {@code null} for
    {@code null}. The copy shares no node and no position vector with the
    source. Half-edges without a parent edge (loops of a single vertex, as
    left by mvfs or lkemr) are copied as they are.
    */
    /// BORROW: `sourceRef`: valid during the call.
    /// OWN (return): new solid; the caller holds it.
    public static PolyhedralBoundedSolid copy(PolyhedralBoundedSolid sourceRef)
    {
        /// OWN: handed to `parentSolidRef`, returned to the caller.
        PolyhedralBoundedSolid target;
        IdentityHashMap<_PolyhedralBoundedSolidVertex,
            _PolyhedralBoundedSolidVertex> vertices;
        IdentityHashMap<_PolyhedralBoundedSolidEdge,
            _PolyhedralBoundedSolidEdge> edges;
        IdentityHashMap<_PolyhedralBoundedSolidHalfEdge,
            _PolyhedralBoundedSolidHalfEdge> halfEdges;
        int i;
        int j;
        int k;

        if ( sourceRef == null ) {
            return null;
        }

        target = new PolyhedralBoundedSolid();
        vertices = new IdentityHashMap<>();
        edges = new IdentityHashMap<>();
        halfEdges = new IdentityHashMap<>();

        for ( i = 0; i < sourceRef.getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vRef = sourceRef.getVerticesList().get(i);
            /// OWN: handed to list `getVerticesList`, handed to list `vertices`.
            _PolyhedralBoundedSolidVertex c = new _PolyhedralBoundedSolidVertex(
                target, vRef.getPosition(), vRef.getId());
            c.setDebugColor(vRef.getDebugColor());
            vertices.put(vRef, c);
        }
        for ( i = 0; i < sourceRef.getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidEdge eRef = sourceRef.getEdgesList().get(i);
            /// OWN: handed to list `getEdgesList`, handed to list `edges`.
            _PolyhedralBoundedSolidEdge c = new _PolyhedralBoundedSolidEdge(
                target);
            c.setId(eRef.getId());
            c.setDebugColor(eRef.getDebugColor());
            edges.put(eRef, c);
        }
        for ( i = 0; i < sourceRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace fRef = sourceRef.getPolygonsList().get(i);
            /// OWN: handed to list `getPolygonsList`, handed to `parentFaceRef`.
            _PolyhedralBoundedSolidFace cf = new _PolyhedralBoundedSolidFace(
                target, fRef.getId());
            for ( j = 0; j < fRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop lRef = fRef.getBoundariesList().get(j);
                /// OWN: handed to `parentLoopRef`.
                _PolyhedralBoundedSolidLoop cl = new _PolyhedralBoundedSolidLoop(
                    cf);
                for ( k = 0; k < lRef.getHalfEdgesList().size(); k++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidHalfEdge heRef = lRef.getHalfEdgesList().get(k);
                    /// OWN: handed to list `getHalfEdgesList`, handed to list `halfEdges`.
                    _PolyhedralBoundedSolidHalfEdge ch =
                        new _PolyhedralBoundedSolidHalfEdge(
                            mapVertex(vertices, target, heRef.getStartingVertex()),
                            cl, target);
                    ch.setId(heRef.getId());
                    ch.setParentEdge(heRef.getParentEdge() == null ? null :
                        mapEdge(edges, target, heRef.getParentEdge()));
                    cl.getHalfEdgesList().add(ch);
                    halfEdges.put(heRef, ch);
                }
                cl.setBoundaryStartHalfEdge(halfEdges.get(
                    lRef.getBoundaryStartHalfEdge()));
            }
        }
        for ( java.util.Map.Entry<_PolyhedralBoundedSolidEdge,
                  _PolyhedralBoundedSolidEdge> entry : edges.entrySet() ) {
            entry.getValue().setRightHalf(halfEdges.get(
                entry.getKey().getRightHalf()));
            entry.getValue().setLeftHalf(halfEdges.get(entry.getKey().getLeftHalf()));
        }
        for ( java.util.Map.Entry<_PolyhedralBoundedSolidVertex,
                  _PolyhedralBoundedSolidVertex> entry : vertices.entrySet() ) {
            entry.getValue().setEmanatingHalfEdge(halfEdges.get(
                entry.getKey().getEmanatingHalfEdge()));
        }
        target.setMaxVertexId(sourceRef.getMaxVertexId());
        target.setMaxFaceId(sourceRef.getMaxFaceId());
        target.setValidationState(sourceRef.isValid());
        return target;
    }

    /** A vertex referenced by a loop but missing from the vertex list. */
    /// BORROW: `targetRef`: valid during the call.
    /// ARENA: `vRef`: vertex of the source solid; released with it.
    /// ARENA (return): vertex of the `verticesList` of the copy; released with it.
    private static _PolyhedralBoundedSolidVertex mapVertex(
        IdentityHashMap<_PolyhedralBoundedSolidVertex,
            _PolyhedralBoundedSolidVertex> vertices,
        PolyhedralBoundedSolid targetRef,
        _PolyhedralBoundedSolidVertex vRef)
    {
        /// OWN: handed to list `getVerticesList`, handed to list `vertices`, returned to the
        /// caller.
        _PolyhedralBoundedSolidVertex c = vertices.get(vRef);
        if ( c == null && vRef != null ) {
            c = new _PolyhedralBoundedSolidVertex(targetRef, vRef.getPosition(), vRef.getId());
            vertices.put(vRef, c);
        }
        return c;
    }

    /** An edge referenced by a half-edge but missing from the edge list. */
    /// BORROW: `targetRef`: valid during the call.
    /// ARENA: `eRef`: edge of the source solid; released with it.
    /// ARENA (return): edge of the `edgesList` of the copy; released with it.
    private static _PolyhedralBoundedSolidEdge mapEdge(
        IdentityHashMap<_PolyhedralBoundedSolidEdge,
            _PolyhedralBoundedSolidEdge> edges,
        PolyhedralBoundedSolid targetRef,
        _PolyhedralBoundedSolidEdge eRef)
    {
        /// OWN: handed to list `getEdgesList`, handed to list `edges`, returned to the caller.
        _PolyhedralBoundedSolidEdge c = edges.get(eRef);
        if ( c == null ) {
            c = new _PolyhedralBoundedSolidEdge(targetRef);
            c.setId(eRef.getId());
            edges.put(eRef, c);
        }
        return c;
    }
}
