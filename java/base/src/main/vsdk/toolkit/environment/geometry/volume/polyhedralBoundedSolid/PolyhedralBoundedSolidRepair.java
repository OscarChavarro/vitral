//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Explicit repairs of a solid. Validation
({@link PolyhedralBoundedSolidValidationEngine}) only reads: it never calls
anything here. A caller that wants a structure repaired asks for it and
gets a report of what changed.

<p>Before plan-stage11 Phase C the repair below ran inside every
validation, so validating a solid could change it.</p>
*/
public final class PolyhedralBoundedSolidRepair
{
    /** What a repair changed. */
    public static final class Report
    {
        private final int relinkedVertices;
        private final int removedVertices;

        private Report(int relinkedVertices, int removedVertices)
        {
            this.relinkedVertices = relinkedVertices;
            this.removedVertices = removedVertices;
        }

        /**
        Vertices whose emanating half-edge was missing or wrong (not
        starting at the vertex, or not a member of its loop) and was set.
        */
        public int getRelinkedVertices()
        {
            return relinkedVertices;
        }

        /** Vertices removed because no half-edge starts at them. */
        public int getRemovedVertices()
        {
            return removedVertices;
        }

        /** True when the repair found nothing to fix. */
        public boolean isClean()
        {
            return relinkedVertices == 0 && removedVertices == 0;
        }

        @Override
        public String toString()
        {
            return "Report{relinkedVertices=" + relinkedVertices +
                ", removedVertices=" + removedVertices + "}";
        }
    }

    private PolyhedralBoundedSolidRepair()
    {
    }

    /**
    Rebuilds the vertex-to-emanating-half-edge links required by the vertex
    node of [MANT1988].10.2.1 and used throughout the Euler operators of
    chapter [MANT1988].11: every vertex is linked to the last half-edge
    that starts at it, in face, loop and half-edge order, and vertices that
    no half-edge starts at are removed from the solid.
    @return what was wrong before the rebuild
    */
    /// BORROW: `solidRef`: valid during the call.
    public static Report remakeEmanatingHalfEdgeReferences(
        PolyhedralBoundedSolid solidRef)
    {
        int relinked = 0;
        int removed = 0;
        int i;
        int j;

        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vRef = solidRef.getVerticesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge heRef = vRef.getEmanatingHalfEdge();
            if ( heRef == null || heRef.getStartingVertex() != vRef ||
                 heRef.getParentLoop() == null ||
                 !heRef.getParentLoop().getHalfEdgesList().contains(heRef) ) {
                relinked++;
            }
            vRef.setEmanatingHalfEdge(null);
        }

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef;
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
                /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heRef;
                /// BORROW: `heRef`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heStartRef;

                loopRef = faceRef.getBoundariesList().get(j);
                heRef = loopRef.getBoundaryStartHalfEdge();
                if ( heRef == null ) {
                    continue;
                }
                heStartRef = heRef;
                do {
                    heRef.getStartingVertex().setEmanatingHalfEdge(heRef);
                    heRef = heRef.next();
                    if ( heRef == null ) {
                        break;
                    }
                } while( heRef != heStartRef );
            }
        }

        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            if ( solidRef.getVerticesList().get(i).getEmanatingHalfEdge() == null ) {
                solidRef.getVerticesList().remove(i);
                relinked--;
                removed++;
                i--;
            }
        }
        return new Report(relinked, removed);
    }
}
