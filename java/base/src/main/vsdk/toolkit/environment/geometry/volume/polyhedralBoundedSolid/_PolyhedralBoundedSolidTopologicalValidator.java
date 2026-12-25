//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Topological validation helpers for the half-edge representation described in
[MANT1988].10.2.1 and [MANT1988].10.2.2.
*/
public class _PolyhedralBoundedSolidTopologicalValidator
{
    private _PolyhedralBoundedSolidTopologicalValidator()
    {
    }

    /**
    Checks the fundamental half-edge consistency expected from the graph and
    identification structure described in [MANT1988].10.2.1 and
    [MANT1988].10.2.2.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateTopologicalIntegrity(PolyhedralBoundedSolid solidRef)
    {
        int i;
        int j;
        int k;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidEdge eRef;
        /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge h1Ref;
        /// BORROW: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge h2Ref;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace fRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop lRef;

        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            eRef = solidRef.getEdgesList().get(i);
            h1Ref = eRef.getRightHalf();
            h2Ref = eRef.getLeftHalf();
            if ( h1Ref == null || h2Ref == null ) {
                Logger.reportMessage(solidRef, VSDK.WARNING, "validateTopologicalIntegrity",
                "Edge with null halfedge!");
                return false;
            }
            if ( h1Ref.getParentLoop().getParentFace().getParentSolid() !=
                 h2Ref.getParentLoop().getParentFace().getParentSolid() ) {
                Logger.reportMessage(solidRef, VSDK.WARNING, "validateTopologicalIntegrity",
                "Edge belonging to two different solids!");
                return false;
            }
        }

        int edgeCount[];
        edgeCount = new int[solidRef.getEdgesList().size()];
        for ( i = 0; i < edgeCount.length; i++ ) {
            edgeCount[i] = 0;
        }

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            fRef = solidRef.getPolygonsList().get(i);
            for ( j = 0; j < fRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
                /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heRef;
                /// BORROW: `heRef`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heStartRef;
                lRef = fRef.getBoundariesList().get(j);

                heRef = lRef.getBoundaryStartHalfEdge();
                if ( heRef == null ) {
                    Logger.reportMessage(solidRef, VSDK.WARNING,
                    "validateTopologicalIntegrity",
                    "Loop without starting halfedge\n" +
                    "Offending solid:\n" +
                    solidRef.toString());
                    return false;
                }
                heStartRef = heRef;
                do {
                    heRef = heRef.next();
                    if ( heRef == null ) {
                        Logger.reportMessage(solidRef, VSDK.WARNING, "validateTopologicalIntegrity",
                        "Not closed loop!");
                        return false;
                    }

                    for ( k = 0; k < edgeCount.length; k++ ) {
                        if ( heRef.getParentEdge() == solidRef.getEdgesList().get(k) ) {
                            edgeCount[k]++;
                            break;
                        }
                    }
                } while( heRef != heStartRef );
            }
        }

        for ( i = 0; i < edgeCount.length; i++ ) {
            if ( edgeCount[i] != 2 ) {
                Logger.reportMessage(solidRef, VSDK.WARNING, "validateTopologicalIntegrity",
                    "Edges with different halfedges than 2!");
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
    @return true when all hold; violations are appended to `msg`.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateBackPointers(PolyhedralBoundedSolid solidRef,
        StringBuilder msg)
    {
        boolean ok = true;
        int i;
        int j;
        int k;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                if ( loopRef.getBoundaryStartHalfEdge() == null ||
                     !loopRef.getHalfEdgesList().contains(
                         loopRef.getBoundaryStartHalfEdge()) ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] has a loop whose start half-edge is not")
                       .append(" a member of the loop.\n");
                    ok = false;
                }
                for ( k = 0; k < loopRef.getHalfEdgesList().size(); k++ ) {
                    if ( loopRef.getHalfEdgesList().get(k).getParentLoop() != loopRef ) {
                        msg.append("  - Face [").append(faceRef.getId())
                           .append("] has a half-edge whose parent loop")
                           .append(" is another loop.\n");
                        ok = false;
                        break;
                    }
                }
            }
        }

        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vRef = solidRef.getVerticesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge heRef = vRef.getEmanatingHalfEdge();
            if ( heRef == null ) {
                msg.append("  - Vertex [").append(vRef.getId())
                   .append("] has no emanating half-edge.\n");
                ok = false;
            }
            else if ( heRef.getStartingVertex() != vRef ) {
                msg.append("  - Vertex [").append(vRef.getId())
                   .append("] emanating half-edge starts at another")
                   .append(" vertex.\n");
                ok = false;
            }
            else if ( heRef.getParentLoop() == null ||
                      !heRef.getParentLoop().getHalfEdgesList().contains(heRef) ) {
                msg.append("  - Vertex [").append(vRef.getId())
                   .append("] emanating half-edge is not a member of its")
                   .append(" loop.\n");
                ok = false;
            }
        }
        return ok;
    }

}
