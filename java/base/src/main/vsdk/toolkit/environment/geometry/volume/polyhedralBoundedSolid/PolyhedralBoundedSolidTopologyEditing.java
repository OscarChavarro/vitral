//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =
//= [.wMANT2008] Mantyla Martti. "Personal Home Page", <<shar>> archive     =
//=     containing the C programs from [MANT1988]. Available at             =
//=     http://www.cs.hut.fi/~mam . Last visited April 12 / 2008.           =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Contains topology-editing operations for `PolyhedralBoundedSolid` that are
built on Euler operators.
*/
public final class PolyhedralBoundedSolidTopologyEditing
{
    private PolyhedralBoundedSolidTopologyEditing()
    {
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void remakeLoopBoundaryStartHalfEdgesReferences(
        PolyhedralBoundedSolid solidRef)
    {
        int i;
        int j;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                loopRef.setParentFace(faceRef);
                if ( loopRef.getHalfEdgesList().size() > 0 ) {
                    loopRef.setBoundaryStartHalfEdge(loopRef.getHalfEdgesList().get(0));
                }
                else {
                    loopRef.setBoundaryStartHalfEdge(null);
                }
            }
        }
    }

    /**
    After section [MANT1988].12.4.2 and program [MANT1988].12.9.
    @param solidRef target solid instance.
    @param faceId face id to glue.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    public static void loopGlue(PolyhedralBoundedSolid solidRef, int faceId)
    {
        /// BORROW: result of `PolyhedralBoundedSolid.findFace`; valid in this method.
        _PolyhedralBoundedSolidFace faceRef;

        faceRef = solidRef.findFace(faceId);
        if ( faceRef == null ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue",
                "Face " + faceId + " not found.");
            return;
        }
        loopGlue(solidRef, faceRef);
    }

    /**
    Glues two coincident loops from a face by applying Euler operators.
    @param solidRef target solid instance.
    @param faceRef face containing at least two loops to glue.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// BORROW: `faceRef`: valid during the call.
    public static void loopGlue(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceRef
    )
    {
        if ( faceRef == null ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue",
                "Null face received.");
            return;
        }
        if ( faceRef.getBoundariesList().size() < 2 ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue",
                "Face " + faceRef.getId() + " does not contain at least two loops.");
            return;
        }

        //-----------------------------------------------------------------
        /// BORROW: `h1nextRef`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge h1Ref;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge h2Ref;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge h1nextRef;

        _PolyhedralBoundedSolidHalfEdge[] gluePair = null;
        int i;
        int j;
        for ( i = 0; i < faceRef.getBoundariesList().size() && gluePair == null; i++ ) {
            for ( j = i + 1; j < faceRef.getBoundariesList().size(); j++ ) {
                gluePair = findMatchingLoopVertices(
                    solidRef,
                    faceRef.getBoundariesList().get(i).getBoundaryStartHalfEdge(),
                    faceRef.getBoundariesList().get(j).getBoundaryStartHalfEdge());
                if ( gluePair != null ) {
                    break;
                }
            }
        }

        if ( gluePair == null ) {
            Logger.reportMessage(solidRef, VSDK.WARNING, "loopGlue",
                "No matching starting vertex found between candidate loops.");
            return;
        }
        h1Ref = gluePair[0];
        h2Ref = gluePair[1];

        if ( isDegenerateLoop(solidRef, h1Ref.getParentLoop()) &&
             isDegenerateLoop(solidRef, h2Ref.getParentLoop()) ) {
            removeLoop(faceRef, h1Ref.getParentLoop());
            removeLoop(faceRef, h2Ref.getParentLoop());
            remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }
        // A degenerate ring (size < 3) cannot be bridged by lmekr without
        // creating a self-loop edge. The gluePair search may return either
        // loop as h1 or h2 — check both to cover the swapped case.
        if ( isDegenerateLoop(solidRef, h2Ref.getParentLoop()) ) {
            removeLoop(faceRef, h2Ref.getParentLoop());
            remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }
        if ( isDegenerateLoop(solidRef, h1Ref.getParentLoop()) ) {
            removeLoop(faceRef, h1Ref.getParentLoop());
            remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
            return;
        }

        PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, h1Ref, h2Ref);
        PolyhedralBoundedSolidEulerOperators.lkev(
            solidRef, h1Ref.previous(), h2Ref.previous());

        while ( h1Ref.next() != h2Ref ) {
            h1nextRef = h1Ref.next();
            PolyhedralBoundedSolidEulerOperators.lmef(
                solidRef,
                h1Ref.next(),
                h1Ref.previous(),
                solidRef.getMaxFaceId() + 1);
            PolyhedralBoundedSolidEulerOperators.lkev(
                solidRef,
                h1Ref.next(),
                (h1Ref.next()).mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators.lkef(
                solidRef,
                h1Ref.mirrorHalfEdge(),
                h1Ref);
            h1Ref = h1nextRef;
        }
        PolyhedralBoundedSolidEulerOperators.lkef(
            solidRef,
            h1Ref.mirrorHalfEdge(),
            h1Ref);
        remakeLoopBoundaryStartHalfEdgesReferences(solidRef);
    }

    /**
    Modifies ids for current solid's vertices, edges, faces and half-edges to
    make them consecutive from 1.
    @param solidRef target solid instance.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static void compactIds(PolyhedralBoundedSolid solidRef)
    {
        int i;
        int j;

        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            solidRef.getVerticesList().get(i).setId(i + 1);
        }
        solidRef.setMaxVertexId(i);
        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            solidRef.getEdgesList().get(i).setId(i + 1);
        }

        int k = 1;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            faceRef.setId(i + 1);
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
                    heRef.setId(k);
                    k++;
                    heRef = heRef.next();
                    if ( heRef == null ) {
                        break;
                    }
                } while( heRef != heStartRef );
            }
        }
        solidRef.setMaxFaceId(i);
    }

    /**
    Finds a pair of coincident vertices between two loops so `loopGlue` can
    start from a geometrically meaningful bridge instead of assuming each loop
    starts at the matching vertex.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when intermediate Boolean topology
    leaves valid loops with arbitrary boundary start half-edges.
    @param solidRef target solid instance.
    @param firstRef start half-edge of the first loop.
    @param secondRef start half-edge of the second loop.
    @return pair of matching half-edges, or null when no match exists.
    */
    /// BORROW: `solidRef`: valid during the call.
    /// ARENA: `firstRef`, `secondRef`: half-edge of the `halfEdgesList` of its loop; released with
    /// the solid.
    private static _PolyhedralBoundedSolidHalfEdge[] findMatchingLoopVertices(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidHalfEdge firstRef,
        _PolyhedralBoundedSolidHalfEdge secondRef)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        if ( firstRef == null || secondRef == null ) {
            return null;
        }

        /// BORROW: parameter `firstRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in
        /// this method.
        _PolyhedralBoundedSolidHalfEdge h1Ref = firstRef;
        do {
            /// BORROW: parameter `secondRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`;
            /// valid in this method.
            _PolyhedralBoundedSolidHalfEdge h2Ref = secondRef;
            do {
                if ( h1Ref.vertexPositionMatch(h2Ref, numericContext.bigEpsilon()) ) {
                    return new _PolyhedralBoundedSolidHalfEdge[] { h1Ref, h2Ref  };
                }
                h2Ref = h2Ref.next();
            } while ( h2Ref != secondRef );
            h1Ref = h1Ref.next();
        } while ( h1Ref != firstRef );

        return null;
    }

    /**
    Detects loops that do not contain enough distinct geometric vertices to
    describe an area.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when cleanup stages produce collapsed
    loops that should be removed instead of glued as regular rings.
    @param solidRef target solid instance.
    @param loopRef loop to evaluate.
    @return true when the loop is degenerate, false otherwise.
    */
    /// BORROW: `solidRef`, `loopRef`: valid during the call.
    private static boolean isDegenerateLoop(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidLoop loopRef)
    {
        if ( loopRef == null || loopRef.getHalfEdgesList().size() < 3 ) {
            return true;
        }

        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
        int distinctCount = 0;
        int i;
        for ( i = 0; i < loopRef.getHalfEdgesList().size(); i++ ) {
            int j;
            for ( j = 0; j < i; j++ ) {
                if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                        loopRef.getHalfEdgesList().get(i).getStartingVertex().getPosition(),
                        loopRef.getHalfEdgesList().get(j).getStartingVertex().getPosition(),
                        numericContext) ) {
                    // Self-touching loop: vertex i shares position with vertex j.
                    // This creates a figure-8 boundary that cannot bound a valid face.
                    Logger.reportMessage(solidRef, VSDK.WARNING, "isDegenerateLoop",
                        "finish: skipped degenerate loop with self-touching boundary "
                        + "(vertex " + loopRef.getHalfEdgesList().get(i).getStartingVertex().getId()
                        + " coincides with vertex "
                        + loopRef.getHalfEdgesList().get(j).getStartingVertex().getId() + ")");
                    return true;
                }
            }
            distinctCount++;
        }
        // A valid face boundary needs at least 3 geometrically distinct vertices.
        return distinctCount < 3;
    }

    /**
    Removes a loop reference from a face without applying a full Euler
    operator, for cases where the loop has already collapsed geometrically.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust around degenerate intermediate loops
    created by Boolean cleanup.
    @param faceRef owner face.
    @param loopRef loop to remove.
    */
    /// BORROW: `faceRef`: valid during the call.
    /// ARENA: `loopRef`: loop of `faceRef`; retired here with its half-edges, released with the
    /// solid.
    private static void removeLoop(_PolyhedralBoundedSolidFace faceRef,
        _PolyhedralBoundedSolidLoop loopRef)
    {
        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            if ( faceRef.getBoundariesList().get(i) == loopRef ) {
                faceRef.getBoundariesList().remove(i);
                return;
            }
        }
    }

    /**
    Detects the duplicated coplanar-ring configuration that can appear after
    boolean result integration. The reorganization is meant to expose the
    pair of coincident loops that `loopglue` consumes in section
    [MANT1988].12.4.2, as required by the maximal-face cleanup from section
    [MANT1988].15.5 and the finishing stage of program [MANT1988].15.15.
    @param solidRef target solid instance.
    @param multiLoopFaceRef multi-loop candidate face.
    @param simpleFaceRef single-loop candidate face.
    @param numericContext numeric tolerance context.
    @return true when a reduction was applied, false otherwise.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// ARENA: `multiLoopFaceRef`, `simpleFaceRef`: face of the solid's `polygonsList`; released
    /// with the solid.
    private static boolean reduceCoincidentSimpleFaceOnMultiLoopFace(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace multiLoopFaceRef,
        _PolyhedralBoundedSolidFace simpleFaceRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        ArrayList<_PolyhedralBoundedSolidLoop> coincidentLoops;
        ArrayList<_PolyhedralBoundedSolidLoop> loopsToMove;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop simpleLoopRef;
        /// BORROW: element of `coincidentLoops`; valid in this method.
        _PolyhedralBoundedSolidLoop outerGlueLoopRef;
        /// BORROW: element of `coincidentLoops`; valid in this method.
        _PolyhedralBoundedSolidLoop duplicateGlueLoopRef;
        int i;

        if ( multiLoopFaceRef == null || simpleFaceRef == null ||
             multiLoopFaceRef == simpleFaceRef ) {
            return false;
        }
        if ( multiLoopFaceRef.getBoundariesList().size() < 2 ||
             simpleFaceRef.getBoundariesList().size() != 1 ) {
            return false;
        }
        /// OWN: used only in this method; released at its end.
        InfinitePlane multiLoopPlane = multiLoopFaceRef.getContainingPlane();
        /// OWN: used only in this method; released at its end.
        InfinitePlane simplePlane = simpleFaceRef.getContainingPlane();
        if ( multiLoopPlane == null || simplePlane == null ) {
            return false;
        }
        if ( !_PolyhedralBoundedSolidBooleanTopologyPredicates.planesCoincidentIgnoringOrientation(multiLoopPlane, simplePlane,
                numericContext.epsilon()) ) {
            return false;
        }

        simpleLoopRef = simpleFaceRef.getBoundariesList().get(0);
        coincidentLoops = new ArrayList<_PolyhedralBoundedSolidLoop>();
        for ( i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop candidateRef;
            candidateRef = multiLoopFaceRef.getBoundariesList().get(i);
            if ( _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincident(candidateRef, simpleLoopRef, numericContext) ) {
                coincidentLoops.add(candidateRef);
            }
        }

        if ( coincidentLoops.size() < 2 ) {
            return false;
        }

        outerGlueLoopRef = coincidentLoops.get(0);
        duplicateGlueLoopRef = coincidentLoops.get(1);
        loopsToMove = new ArrayList<_PolyhedralBoundedSolidLoop>();
        for ( i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop candidateRef;
            candidateRef = multiLoopFaceRef.getBoundariesList().get(i);
            if ( candidateRef != outerGlueLoopRef && candidateRef != duplicateGlueLoopRef ) {
                loopsToMove.add(candidateRef);
            }
        }

        if ( loopsToMove.isEmpty() ) {
            return false;
        }

        for ( i = 0; i < loopsToMove.size(); i++ ) {
            if ( !PolyhedralBoundedSolidEulerOperators.lringmv(
                    solidRef, loopsToMove.get(i), simpleFaceRef, false) ) {
                return false;
            }
        }

        if ( multiLoopFaceRef.getBoundariesList().size() != 2 ) {
            return false;
        }

        PolyhedralBoundedSolidEulerOperators.lringmv(
            solidRef, outerGlueLoopRef, multiLoopFaceRef, true);
        loopGlue(solidRef, multiLoopFaceRef.getId());
        return true;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static boolean hasCoincidentMultiLoopReductionCandidate(
        _PolyhedralBoundedSolidFace faceARef,
        _PolyhedralBoundedSolidFace faceBRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        return countCoincidentLoops(faceARef, faceBRef, numericContext) >= 2 ||
               countCoincidentLoops(faceBRef, faceARef, numericContext) >= 2;
    }

    /// BORROW: `multiLoopFaceRef`, `simpleFaceRef`: valid during the call.
    private static int countCoincidentLoops(
        _PolyhedralBoundedSolidFace multiLoopFaceRef,
        _PolyhedralBoundedSolidFace simpleFaceRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;
        int coincidentCount;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidLoop simpleLoopRef;

        if ( multiLoopFaceRef == null || simpleFaceRef == null ||
             multiLoopFaceRef.getBoundariesList().size() < 2 ||
             simpleFaceRef.getBoundariesList().size() != 1 ) {
            return 0;
        }

        simpleLoopRef = simpleFaceRef.getBoundariesList().get(0);
        coincidentCount = 0;
        for ( i = 0; i < multiLoopFaceRef.getBoundariesList().size(); i++ ) {
            if ( _PolyhedralBoundedSolidBooleanTopologyPredicates.loopsCoincident(multiLoopFaceRef.getBoundariesList().get(i), simpleLoopRef,
                    numericContext) ) {
                coincidentCount++;
            }
        }
        return coincidentCount;
    }

    /// BORROW: `solidRef`, `edgeRef`: valid during the call.
    private static void removeEdgeRecord(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidEdge edgeRef)
    {
        int i;

        if ( edgeRef == null ) {
            return;
        }

        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            if ( solidRef.getEdgesList().get(i) == edgeRef ) {
                solidRef.getEdgesList().remove(i);
                return;
            }
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    /// ARENA: `faceRef`: face of the solid; taken out of `polygonsList` here when it has no loops.
    /// ARENA: `loopRef`: loop of `faceRef`; taken out of its `boundariesList` here when it is
    /// empty.
    private static void removeEmptyLoopAndFaceIfNeeded(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceRef,
        _PolyhedralBoundedSolidLoop loopRef)
    {
        if ( faceRef == null || loopRef == null ) {
            return;
        }

        if ( loopRef.getHalfEdgesList().size() == 0 ) {
            faceRef.getBoundariesList().locateWindowAtElem(loopRef);
            faceRef.getBoundariesList().removeElemAtWindow();
        }

        if ( faceRef.getBoundariesList().size() == 0 ) {
            solidRef.getPolygonsList().locateWindowAtElem(faceRef);
            solidRef.getPolygonsList().removeElemAtWindow();
        }
    }

    /**
    Repairs a duplicated geometric strut represented as two consecutive
    topological edges over the same geometric segment, each mirrored on
    different faces.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust when `maximizeFaces` encounters the
    kind of duplicated geometric strut that can survive Boolean connect/finish.
    @param solidRef target solid instance.
    @param firstRef first consecutive half-edge.
    @param secondRef second consecutive half-edge.
    @param iteration current cleanup iteration.
    @return true when a repair was applied, false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call.
    /// ARENA: `firstRef`, `secondRef`: half-edge of the solid; taken out of its loop here.
    private static boolean zipConsecutiveGeometricDanglingEdgePair(
        PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidHalfEdge firstRef,
        _PolyhedralBoundedSolidHalfEdge secondRef,
        int iteration)
    {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge firstMirrorRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge secondMirrorRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this method.
        _PolyhedralBoundedSolidEdge keptEdgeRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentEdge`; valid in this method.
        _PolyhedralBoundedSolidEdge droppedEdgeRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getParentLoop`; valid in this method.
        _PolyhedralBoundedSolidLoop degenerateLoopRef;
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this method.
        _PolyhedralBoundedSolidFace degenerateFaceRef;

        firstMirrorRef = firstRef.mirrorHalfEdge();
        secondMirrorRef = secondRef.mirrorHalfEdge();
        if ( firstMirrorRef == null || secondMirrorRef == null ||
             firstMirrorRef.getParentLoop() == null || secondMirrorRef.getParentLoop() == null ||
             firstMirrorRef.getParentLoop().getParentFace() == null ||
             secondMirrorRef.getParentLoop().getParentFace() == null ||
             firstMirrorRef.getParentLoop().getParentFace() ==
             secondMirrorRef.getParentLoop().getParentFace() ) {
            return false;
        }

        keptEdgeRef = firstRef.getParentEdge();
        droppedEdgeRef = secondRef.getParentEdge();
        degenerateLoopRef = firstRef.getParentLoop();
        degenerateFaceRef = degenerateLoopRef.getParentFace();

        degenerateLoopRef.unlistHalfEdge(firstRef);
        degenerateLoopRef.unlistHalfEdge(secondRef);

        removeEdgeRecord(solidRef, droppedEdgeRef);
        keptEdgeRef.setRightHalf(firstMirrorRef);
        keptEdgeRef.setLeftHalf(secondMirrorRef);
        firstMirrorRef.setParentEdge(keptEdgeRef);
        secondMirrorRef.setParentEdge(keptEdgeRef);

        PolyhedralBoundedSolidEulerOperators.lkef(solidRef, firstMirrorRef, secondMirrorRef);
        removeEmptyLoopAndFaceIfNeeded(solidRef, degenerateFaceRef, degenerateLoopRef);
        return true;
    }

    /**
    Searches the solid for a duplicated geometric strut that can be repaired
    by `zipConsecutiveGeometricDanglingEdgePair`.

    This helper is not part of the original [MANT1988] text; it was added to
    make the implementation more robust by broadening maximal-face cleanup
    beyond the exact topological cases described in the book.
    @param solidRef target solid instance.
    @param numericContext numeric tolerance context.
    @param iteration current cleanup iteration.
    @return true when a repair was applied, false otherwise.
    */
    /// BORROW: `solidRef`: valid during the call.
    private static boolean zipConsecutiveGeometricDanglingEdgePairs(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        int iteration)
    {
        int i;
        int j;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge firstRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge secondRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge firstMirrorRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge secondMirrorRef;
        /// OWN: used only in this method; released at its end.
        InfinitePlane firstMirrorPlane;
        /// OWN: used only in this method; released at its end.
        InfinitePlane secondMirrorPlane;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                int k;

                if ( loopRef.getHalfEdgesList().size() < 2 ) {
                    continue;
                }

                for ( k = 0; k < loopRef.getHalfEdgesList().size(); k++ ) {
                    firstRef = loopRef.getHalfEdgesList().get(k);
                    secondRef = firstRef.next();
                    if ( secondRef == null || firstRef == secondRef ||
                         firstRef.getParentEdge() == null ||
                         secondRef.getParentEdge() == null ||
                         firstRef.getParentEdge() == secondRef.getParentEdge() ||
                         firstRef.getStartingVertex() == null ||
                         secondRef.getStartingVertex() == null ) {
                        continue;
                    }

                    if ( !PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                            firstRef.getStartingVertex().getPosition(),
                            secondRef.getStartingVertex().getPosition(),
                            numericContext) ) {
                        continue;
                    }

                    firstMirrorRef = firstRef.mirrorHalfEdge();
                    secondMirrorRef = secondRef.mirrorHalfEdge();
                    if ( firstMirrorRef == null || secondMirrorRef == null ||
                         firstMirrorRef.getParentLoop() == null ||
                         secondMirrorRef.getParentLoop() == null ||
                         firstMirrorRef.getParentLoop().getParentFace() == null ||
                         secondMirrorRef.getParentLoop().getParentFace() == null ||
                         firstMirrorRef.getParentLoop().getParentFace() ==
                         secondMirrorRef.getParentLoop().getParentFace() ) {
                        continue;
                    }

                    firstMirrorPlane =
                        firstMirrorRef.getParentLoop().getParentFace().getContainingPlane();
                    secondMirrorPlane =
                        secondMirrorRef.getParentLoop().getParentFace().getContainingPlane();
                    if ( firstMirrorPlane == null || secondMirrorPlane == null ) {
                        continue;
                    }
                    if ( !_PolyhedralBoundedSolidBooleanTopologyPredicates.planesCoincidentIgnoringOrientation(
                            firstMirrorPlane,
                            secondMirrorPlane,
                            numericContext.epsilon()) ) {
                        continue;
                    }

                    return zipConsecutiveGeometricDanglingEdgePair(
                        solidRef, firstRef, secondRef, iteration);
                }
            }
        }
        return false;
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void remakeEmanatingHalfedgesReferences(
        PolyhedralBoundedSolid solidRef)
    {
        PolyhedralBoundedSolidRepair.remakeEmanatingHalfEdgeReferences(solidRef);
    }

    /**
    Removes all "inessential" edges of current solid (i.e. edges that
    separates two coplanar faces, or that occurs just in a single face).
    This is an answer to problem [MANT1988].15.2.
    For some operations on solid polyhedra such as boolean set operations,
    it is required that faces of solids be "maximal", i.e. that all coplanar
    neighbor faces have been combined, and all "inessential" edges have been
    removed, as noted on section [MANT1988].15.5. Current implementation also
    performs an additional coplanar-ring reduction so that coincident sheets
    can be eliminated with `loopglue`, consistent with section
    [MANT1988].12.4.2 and the result-finishing strategy of program
    [MANT1988].15.15.
    @param solid target solid instance.
    */
    /**
    Planarity guard: collects vertices from both loops of an edge's two
    adjacent faces and checks that all combined points are coplanar. Prevents
    {@code maximizeFaces} from merging two faces whose union would be
    non-planar even though their individual planes nominally overlap.
    */
    /// BORROW: `rightHalfRef`, `leftHalfRef`: valid during the call.
    private static boolean wouldMergedFaceBeCoplanar(
        _PolyhedralBoundedSolidHalfEdge rightHalfRef,
        _PolyhedralBoundedSolidHalfEdge leftHalfRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        ArrayList<Vector3Dd> points = new ArrayList<>();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge startRef;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge curRef;

        startRef = rightHalfRef.getParentLoop().getBoundaryStartHalfEdge();
        curRef = startRef;
        if ( curRef != null ) {
            do {
                if ( curRef.getStartingVertex() != null &&
                     curRef.getStartingVertex().getPosition() != null ) {
                    points.add(curRef.getStartingVertex().getPosition());
                }
                curRef = curRef.next();
            } while ( curRef != null && curRef != startRef );
        }
        startRef = leftHalfRef.getParentLoop().getBoundaryStartHalfEdge();
        curRef = startRef;
        if ( curRef != null ) {
            do {
                if ( curRef.getStartingVertex() != null &&
                     curRef.getStartingVertex().getPosition() != null ) {
                    points.add(curRef.getStartingVertex().getPosition());
                }
                curRef = curRef.next();
            } while ( curRef != null && curRef != startRef );
        }
        return PolyhedralBoundedSolidGeometricValidator
            .validateFacePointsAreCoplanar(points, numericContext);
    }

    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    public static void maximizeFaces(PolyhedralBoundedSolid solidRef)
    {
        int i;
        int j;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidEdge eRef;
        /// BORROW: `heStartRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`, result of
        /// `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;
        /// OWN: used only in this method; released at its end.
        InfinitePlane a;
        /// OWN: used only in this method; released at its end.
        InfinitePlane b;
        Vector3Dd p0;
        Vector3Dd p1;
        Vector3Dd p2;
        /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`, result of
        /// `_PolyhedralBoundedSolidEdge.getLeftHalf`, result of
        /// `_PolyhedralBoundedSolidVertex.getEmanatingHalfEdge`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heStartRef;
        boolean restart;
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext;
        int iteration;

        restart = true;
        iteration = 0;
        while ( restart ) {
            restart = false;
            iteration++;
            numericContext = PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);
            remakeEmanatingHalfedgesReferences(solidRef);
            //- Collapse residual line-faces --------------------------------
            for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidFace faceRef;
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef;
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid
                /// in this method.
                _PolyhedralBoundedSolidHalfEdge collapseHeRef;
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in
                /// this method.
                _PolyhedralBoundedSolidHalfEdge neighborHeRef;

                faceRef = solidRef.getPolygonsList().get(i);
                if ( faceRef.getBoundariesList().size() != 1 ) {
                    continue;
                }
                loopRef = faceRef.getBoundariesList().get(0);
                if ( loopRef.getHalfEdgesList().size() != 2 ) {
                    continue;
                }
                collapseHeRef = loopRef.getBoundaryStartHalfEdge();
                if ( collapseHeRef == null ) {
                    continue;
                }
                neighborHeRef = collapseHeRef.mirrorHalfEdge();
                if ( collapseHeRef.getParentEdge() == null || neighborHeRef == null ||
                     neighborHeRef.getParentLoop() == null ||
                     neighborHeRef.getParentLoop().getParentFace() == null ||
                     neighborHeRef.getParentLoop().getParentFace() == faceRef ) {
                    continue;
                }
                PolyhedralBoundedSolidEulerOperators.lkef(
                    solidRef, collapseHeRef, neighborHeRef);
                restart = true;
                break;
            }
            if ( restart ) {
                continue;
            }

            //- Eliminate null edges --------------------------------------
            for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
                eRef = solidRef.getEdgesList().get(i);
                p1 = eRef.getRightHalf().getStartingVertex().getPosition();
                p2 = eRef.getLeftHalf().getStartingVertex().getPosition();
                if ( PolyhedralBoundedSolidNumericPolicy
                    .pointsCoincident(p1, p2, numericContext) ) {
                    PolyhedralBoundedSolidEulerOperators.lkev(
                        solidRef, eRef.getRightHalf(), eRef.getLeftHalf());
                    restart = true;
                    break;
                }
            }
            if ( restart ) {
                continue;
            }

            //- Zip duplicated geometric struts ---------------------------
            if ( zipConsecutiveGeometricDanglingEdgePairs(
                    solidRef, numericContext, iteration) ) {
                restart = true;
                continue;
            }

            //- Join coplanar faces ---------------------------------------
            for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
                eRef = solidRef.getEdgesList().get(i);
                a = eRef.getRightHalf().getParentLoop().getParentFace().getContainingPlane();
                b = eRef.getLeftHalf().getParentLoop().getParentFace().getContainingPlane();
                if ( eRef.getRightHalf().getParentLoop().getParentFace() ==
                     eRef.getLeftHalf().getParentLoop().getParentFace() &&
                     eRef.getRightHalf().getParentLoop() != eRef.getLeftHalf().getParentLoop() ) {
                    // Case 1: need to remove an edge separating to
                    // different coplanar faces (join faces). Order doesn't
                    // matter.
                    PolyhedralBoundedSolidEulerOperators.lkemr(
                        solidRef, eRef.getRightHalf(), eRef.getLeftHalf());
                    restart = true;
                    break;
                }
                else if ( a != null && b != null &&
                          a.overlapsWith(b, numericContext.epsilon()) &&
                          eRef.getRightHalf().getParentLoop() != eRef.getLeftHalf().getParentLoop() ) {
                    if ( hasCoincidentMultiLoopReductionCandidate(
                             eRef.getRightHalf().getParentLoop().getParentFace(),
                             eRef.getLeftHalf().getParentLoop().getParentFace(),
                             numericContext) ) {
                        continue;
                    }
                    // Planarity guard: even though both face planes overlap,
                    // the merged polygon may be non-planar due to
                    // floating-point drift (e.g. triangulated curved
                    // surfaces). Skip if the combined vertex set is not
                    // coplanar.
                    if ( !wouldMergedFaceBeCoplanar(
                             eRef.getRightHalf(), eRef.getLeftHalf(), numericContext) ) {
                        continue;
                    }
                    PolyhedralBoundedSolidEulerOperators.lkef(
                        solidRef, eRef.getRightHalf(), eRef.getLeftHalf());
                    restart = true;
                    break;
                }
                else if ( eRef.getRightHalf().getParentLoop().getParentFace() ==
                          eRef.getLeftHalf().getParentLoop().getParentFace() &&
                          eRef.getRightHalf().getParentLoop() == eRef.getLeftHalf().getParentLoop() &&
                          (eRef.getLeftHalf() == eRef.getRightHalf().next() ||
                           eRef.getRightHalf() == eRef.getLeftHalf().next()) ) {
                    // Case 3:. Need to remove a dangling edge, with two
                    // half-edges lying over the same face. Do not remove any
                    // face, rather, remove the dangling edge and its dangling
                    // vertex. To test, use object from figure [MANT1988].15.1.
                    // or code from SimpleTestGeometryLibrary method
                    // createTestObjectPairMANT1988_15_1
                    if ( eRef.getLeftHalf() == eRef.getRightHalf().next() ) {
                        heStartRef = eRef.getLeftHalf();
                    }
                    else {
                        heStartRef = eRef.getRightHalf();
                    }
                    PolyhedralBoundedSolidEulerOperators.lkev(
                        solidRef, heStartRef, heStartRef.mirrorHalfEdge());
                    restart = true;
                    break;
                }
                else if ( eRef.getRightHalf().getParentLoop().getParentFace() ==
                          eRef.getLeftHalf().getParentLoop().getParentFace() &&
                          eRef.getRightHalf().getParentLoop() == eRef.getLeftHalf().getParentLoop() &&
                          (eRef.getLeftHalf() != eRef.getRightHalf().next() &&
                           eRef.getRightHalf() != eRef.getLeftHalf().next()) ) {
                    // Case 4. Need to remove an edge on a self-intersecting
                    // loop, causing that loop to break on two rings. To test
                    // use "buildCsgTest4" pair on
                    // PolyhedralBoundedSolidModelingTools testsuite program
                    // (union of two L-shaped boxes to form a hollowed brick).
                    // It is important to break the loops in such a way that
                    // bigger loop be the first loop, and smaller loop is the
                    // inner ring.

                    // Estimate the size of semiloop starting at e.leftHalf
                    /// OWN: used only in this method; released at its end.
                    double minmax[] = solidRef.getMinMax();
                    Vector3Dd min =
                        new Vector3Dd(minmax[3], minmax[4], minmax[5]);
                    Vector3Dd max =
                        new Vector3Dd(minmax[0], minmax[1], minmax[2]);
                    Vector3Dd p;
                    heStartRef = eRef.getLeftHalf();
                    heRef = heStartRef;
                    do {
                        heRef = heRef.next();
                        if ( heRef == null ) {
                            // Loop is not closed!
                            break;
                        }
                        p = heRef.getStartingVertex().getPosition();
                        if ( p.x() > max.x() ) max = max.withX(p.x());
                        if ( p.y() > max.y() ) max = max.withY(p.y());
                        if ( p.z() > max.z() ) max = max.withZ(p.z());
                        if ( p.x() < min.x() ) min = min.withX(p.x());
                        if ( p.y() < min.y() ) min = min.withY(p.y());
                        if ( p.z() < min.z() ) min = min.withZ(p.z());
                    } while( heRef != heStartRef && heRef != eRef.getRightHalf());
                    double leftDistance = Vector3Dd.distance(min, max);

                    // Estimate the size of semiloop starting at e.rightHalf
                    min = new Vector3Dd(minmax[3], minmax[4], minmax[5]);
                    max = new Vector3Dd(minmax[0], minmax[1], minmax[2]);
                    heStartRef = eRef.getRightHalf();
                    heRef = heStartRef;
                    do {
                        heRef = heRef.next();
                        if ( heRef == null ) {
                            // Loop is not closed!
                            break;
                        }
                        p = heRef.getStartingVertex().getPosition();
                        if ( p.x() > max.x() ) max = max.withX(p.x());
                        if ( p.y() > max.y() ) max = max.withY(p.y());
                        if ( p.z() > max.z() ) max = max.withZ(p.z());
                        if ( p.x() < min.x() ) min = min.withX(p.x());
                        if ( p.y() < min.y() ) min = min.withY(p.y());
                        if ( p.z() < min.z() ) min = min.withZ(p.z());
                    } while( heRef != heStartRef && heRef != eRef.getLeftHalf());
                    double rightDistance = Vector3Dd.distance(min, max);

                    // Determine outer loop acording to major extent
                    /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`, result of
                    /// `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this method.
                    _PolyhedralBoundedSolidHalfEdge heOuterRef;
                    /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`, result of
                    /// `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this method.
                    _PolyhedralBoundedSolidHalfEdge heInnerRef;

                    if ( leftDistance > rightDistance ) {
                        heOuterRef = eRef.getLeftHalf();
                        heInnerRef = eRef.getRightHalf();
                    }
                    else {
                        heOuterRef = eRef.getRightHalf();
                        heInnerRef = eRef.getLeftHalf();
                    }
                    PolyhedralBoundedSolidEulerOperators.lkemr(
                        solidRef, heInnerRef, heOuterRef);
                    restart = true;
                    break;
                }
            }
            if ( restart ) {
                continue;
            }

            //- Merge coplanar overlapping faces when one lies entirely over
            //- another that already carries rings. This completes the
            //- "maximal face" reduction expected by [MANT1988].15.5.
            // Which faces have a plane is computed once per sweep: the sweep
            // restarts as soon as a reduction changes the solid.
            boolean[] hasPlane = new boolean[solidRef.getPolygonsList().size()];
            for ( i = 0; i < hasPlane.length; i++ ) {
                hasPlane[i] = solidRef.getPolygonsList().get(i)
                    .getContainingPlane() != null;
            }
            for ( i = 0; i < solidRef.getPolygonsList().size() && !restart; i++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidFace faceARef = solidRef.getPolygonsList().get(i);
                if ( !hasPlane[i] ) {
                    continue;
                }
                for ( j = i + 1; j < solidRef.getPolygonsList().size(); j++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidFace faceBRef = solidRef.getPolygonsList().get(j);
                    if ( !hasPlane[j] ) {
                        continue;
                    }

                    if ( reduceCoincidentSimpleFaceOnMultiLoopFace(
                             solidRef, faceARef, faceBRef, numericContext) ||
                         reduceCoincidentSimpleFaceOnMultiLoopFace(
                             solidRef, faceBRef, faceARef, numericContext) ) {
                        restart = true;
                        break;
                    }
                }
            }
            if ( restart ) {
                continue;
            }

            //- Eliminate vertices between colinear edges -----------------
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`; valid in this
            /// method.
            _PolyhedralBoundedSolidHalfEdge heMirrorRef;
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidVertex vRef;
            int nedges;

            for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
                vRef = solidRef.getVerticesList().get(i);
                heStartRef = vRef.getEmanatingHalfEdge();
                if ( heStartRef == null ) {
                    continue;
                }
                heRef = heStartRef;
                nedges = 0;
                j = 0;
                do {
                    nedges++;
                    if ( nedges > 2 ) break;

                    if ( heRef == null ) {
                        throw new VSDKFatalException(
                "maximizeFaces: Inconsistent model! Null HalfEdge. Check.");
                    }

                    heMirrorRef = heRef.mirrorHalfEdge();
                    if ( heMirrorRef == null ) {
                        nedges = 0;
                        continue;
                    }

                    heRef = heMirrorRef.next();
                    if ( heRef == null ) {
                        throw new VSDKFatalException(
                "maximizeFaces: Inconsistent model! HalfEdge without next. Check.");
                    }
                    j++;
                } while ( heRef != heStartRef );

                if ( nedges == 2 ) {
                    p0 = heStartRef.getStartingVertex().getPosition();
                    p1 = heStartRef.next().getStartingVertex().getPosition().subtract(p0);
                    p2 = heStartRef.previous().getStartingVertex().getPosition().subtract(p0);
                    if ( PolyhedralBoundedSolidNumericPolicy
                        .vectorsColinear(p1, p2, numericContext) ) {
                        if ( p1.dotProduct(p2) < 0 ) {
                            PolyhedralBoundedSolidEulerOperators.lkev(
                                solidRef, heStartRef, heStartRef.mirrorHalfEdge());
                            restart = true;
                            break;
                        }
                    }
                }
            }
        }

        //- Eliminate rings with a single vertex --------------------------
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge outerloopheRef;

            // Any loop with edges will do: merging faces can leave the
            // single vertex first in the list
            for ( j = 0; j < faceRef.getBoundariesList().size() - 1 &&
                  faceRef.getBoundariesList().get(j).getHalfEdgesList().size() == 1;
                  j++ );
            outerloopheRef = faceRef.getBoundariesList().get(j).getBoundaryStartHalfEdge();

            // Backwards, because each ring found is removed from the list
            for ( j = faceRef.getBoundariesList().size() - 1; j >= 0; j-- ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef;

                loopRef = faceRef.getBoundariesList().get(j);
                if ( loopRef == outerloopheRef.getParentLoop() ) {
                    continue;
                }
                heRef = loopRef.getBoundaryStartHalfEdge();
                if ( heRef == null ) {
                    throw new VSDKFatalException(
                "maximizeFaces: Inconsistent model! Ring without half-edges. Check.");
                }
                if ( heRef.getParentEdge() == null ||
                     loopRef.getHalfEdgesList().size() == 1 ) {
                    // Kill ring
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid
                    /// in this method.
                    _PolyhedralBoundedSolidVertex vtodeleteRef;
                    vtodeleteRef = heRef.getStartingVertex();
                    PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, outerloopheRef, heRef);

                    // Kill edge and vertex
                    /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                    _PolyhedralBoundedSolidLoop newloopRef;
                    newloopRef = outerloopheRef.getParentLoop();

                    /// BORROW: `outerloopheRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`;
                    /// valid in this method.
                    _PolyhedralBoundedSolidHalfEdge hejRef;
                    hejRef = outerloopheRef;
                    do {
                        hejRef = hejRef.next();
                        if ( hejRef == null ) {
                            // Loop is not closed!
                            break;
                        }
                        if ( hejRef.getStartingVertex() == vtodeleteRef) {
                            PolyhedralBoundedSolidEulerOperators.lkev(
                                solidRef, hejRef, hejRef.mirrorHalfEdge());
                            break;
                        }
                    } while( hejRef != outerloopheRef );
                }
            }
        }
        // Here should be a code searching for faces inside faces ...
        remakeEmanatingHalfedgesReferences(solidRef);
    }

    /**
    Removes edges whose two endpoints are geometrically coincident, merging
    the two vertices into one via {@code lkev}.  The repair is iterative:
    each pass restarts from the beginning of the edge list because {@code lkev}
    modifies the list.  Only edges where BOTH half-edge endpoints are within
    {@code context.bigEpsilon()} of each other are collapsed; the surviving
    vertex keeps the position of the half-edge's {@code startingVertex}.
    <p>
    This corresponds to the pre-processing step of [MANT1988].15 that ensures
    no geometrically degenerate edges exist before {@code setOpGenerate}.
    @param solidRef target solid instance.
    @param context tolerance context used to detect coincidence.
    @return number of edges collapsed.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static int weldCoincidentVertices(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context)
    {
        int weldCount;
        boolean found;
        int i;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidEdge edgeRef;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex v1Ref;
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex v2Ref;

        weldCount = 0;
        do {
            found = false;
            for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
                edgeRef = solidRef.getEdgesList().get(i);
                if ( edgeRef == null ||
                     edgeRef.getRightHalf() == null ||
                     edgeRef.getLeftHalf() == null ||
                     edgeRef.getRightHalf().getStartingVertex() == null ||
                     edgeRef.getLeftHalf().getStartingVertex() == null ) {
                    continue;
                }
                v1Ref = edgeRef.getRightHalf().getStartingVertex();
                v2Ref = edgeRef.getLeftHalf().getStartingVertex();
                if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                         v1Ref.getPosition(), v2Ref.getPosition(), context) ) {
                    PolyhedralBoundedSolidEulerOperators.lkev(
                        solidRef, edgeRef.getRightHalf(), edgeRef.getLeftHalf());
                    weldCount++;
                    found = true;
                    break;
                }
            }
        } while ( found );
        return weldCount;
    }
}
