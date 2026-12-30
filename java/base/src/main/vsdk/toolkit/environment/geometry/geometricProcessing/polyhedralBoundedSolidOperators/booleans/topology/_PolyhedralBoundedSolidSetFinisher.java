//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidGeometricValidator;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFaceGeometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidTopologyEditing;

import static vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators._SetOperationTrace.tracePipelineSummary;

/**
Finish stage (big phase 4) for set operations, corresponding to the answer
integration step of program [MANT1988].15.15.
*/
final class _PolyhedralBoundedSolidSetFinisher
    extends _PolyhedralBoundedSolidOperator
{
    /** §9.2 instrumentation: faces triangulated in the most recent finish(). */
    private static final ThreadLocal<int[]> lastTriangulatedFaceCount =
        ThreadLocal.withInitial(() -> new int[1]);


    static int getLastTriangulatedFaceCount()
    {
        return lastTriangulatedFaceCount.get()[0];
    }

    /**
    Restores the planar-face invariant of [MANT1988].10.2.1. The vertices
    that the operation adds to a face are on its plane up to the tolerance
    only, and the faces that it joins can have different normals, so some
    faces of the result need to be divided in triangles.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    static void triangulateNonPlanarFaces(PolyhedralBoundedSolid solidRef)
    {
        int i;
        int safetyCount;
        int maxIterations;
        int initialCount;

        lastTriangulatedFaceCount.get()[0] = 0;
        i = 0;
        safetyCount = 0;
        initialCount = solidRef.getPolygonsList().size();
        maxIterations = 50 * (initialCount + 1);
        while ( i < solidRef.getPolygonsList().size() &&
                safetyCount < maxIterations ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef;
            int loopSize;

            safetyCount++;
            faceRef = solidRef.getPolygonsList().get(i);
            if ( PolyhedralBoundedSolidGeometricValidator.
                    validateFaceIsPlanar(faceRef) ) {
                i++;
                continue;
            }
            loopSize = faceRef.getBoundariesList().get(0).getHalfEdgesList().size();
            if ( faceRef.getBoundariesList().size() == 1 && loopSize <= 3 ) {
                // Degenerate or collinear small face.
                /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                _PolyhedralBoundedSolidLoop loop0Ref =
                    faceRef.getBoundariesList().get(0);
                // §9.5-degenerate: size-1 self-referential face with orphaned
                // mirror cannot be killed via lkef. Prune it directly — the
                // edge is dangling (mirror has no parentLoop) so removing the
                // face and edge is safe and leaves the solid consistent.
                if ( loopSize == 1 &&
                     loop0Ref.getHalfEdgesList().get(0) != null &&
                     loop0Ref.getHalfEdgesList().get(0).next() ==
                         loop0Ref.getHalfEdgesList().get(0) ) {
                    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the
                    /// solid.
                    _PolyhedralBoundedSolidHalfEdge h0Ref =
                        loop0Ref.getHalfEdgesList().get(0);
                    if ( h0Ref.mirrorHalfEdge() == null ||
                         h0Ref.mirrorHalfEdge().getParentLoop() == null ) {
                        solidRef.getPolygonsList().remove(i);
                        if ( h0Ref.getParentEdge() != null ) {
                            int edgeIdx;
                            for ( edgeIdx = 0;
                                  edgeIdx < solidRef.getEdgesList().size();
                                  edgeIdx++ ) {
                                if ( solidRef.getEdgesList().get(edgeIdx) ==
                                     h0Ref.getParentEdge() ) {
                                    solidRef.getEdgesList().remove(edgeIdx);
                                    break;
                                }
                            }
                        }
                        continue; // don't increment i: next face slides to i
                    }
                }
                // Try to absorb into adjacent face via lkef. When lkef
                // succeeds, the absorbed vertices may make the adjacent face
                // non-planar; restart the scan from index 0 so it is re-checked.
                boolean killed = false;
                int k;
                for ( k = 0; k < loop0Ref.getHalfEdgesList().size(); k++ ) {
                    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the
                    /// solid.
                    _PolyhedralBoundedSolidHalfEdge hRef =
                        loop0Ref.getHalfEdgesList().get(k);
                    if ( hRef != null &&
                         hRef.mirrorHalfEdge() != null &&
                         hRef.mirrorHalfEdge().getParentLoop() != null &&
                         hRef.mirrorHalfEdge().getParentLoop().getParentFace() != faceRef ) {
                        PolyhedralBoundedSolidEulerOperators.lkef(
                            solidRef, hRef.mirrorHalfEdge(), hRef);
                        killed = true;
                        break;
                    }
                }
                if ( killed ) {
                    i = 0; // restart to re-check faces that absorbed the triangle
                } else {
                    i++;
                }
                continue;
            }
            lastTriangulatedFaceCount.get()[0] +=
                _PolyhedralBoundedSolidFaceTriangulator.triangulate(solidRef,
                    faceRef);
            i++;
        }
    }

    /** Adds to `reached` every face connected to `seedRef` through edges. */
    /// ARENA: `seedRef`: face of the solid's `polygonsList`; released with the solid.
    /// BORROW: `componentRef`: valid during the call.
    private static void flood(_PolyhedralBoundedSolidFace seedRef,
        IdentityHashMap<_PolyhedralBoundedSolidFace, Boolean>
            reached,
        ArrayList<_PolyhedralBoundedSolidFace> componentRef)
    {
        ArrayList<_PolyhedralBoundedSolidFace> pending =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        int i;

        if ( seedRef == null || reached.containsKey(seedRef) ) {
            return;
        }
        reached.put(seedRef, Boolean.TRUE);
        pending.add(seedRef);
        while ( !pending.isEmpty() ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef =
                pending.remove(pending.size() - 1);
            if ( componentRef != null ) {
                componentRef.add(faceRef);
            }
            for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
                /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge startRef =
                    loopRef.getBoundaryStartHalfEdge();
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge heRef = startRef;
                int guard = loopRef.getHalfEdgesList().size();
                if ( startRef == null ) {
                    continue;
                }
                do {
                    /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the
                    /// solid.
                    _PolyhedralBoundedSolidHalfEdge mateRef =
                        heRef.mirrorHalfEdge();
                    if ( mateRef != null && mateRef.getParentLoop() != null &&
                         mateRef.getParentLoop().getParentFace() != null &&
                         !reached.containsKey(mateRef.getParentLoop().getParentFace()) ) {
                        reached.put(mateRef.getParentLoop().getParentFace(), Boolean.TRUE);
                        pending.add(mateRef.getParentLoop().getParentFace());
                    }
                    heRef = heRef.next();
                    guard--;
                } while ( heRef != null && heRef != startRef && guard >= 0 );
            }
        }
    }

    //= Shells that the curve does not cut =================================

    /**
    One face of every shell of `solidRef` that no cut reaches and that the
    result takes. The whole shell is on the same side of `otherRef`: the one of
    any of its points that is not a plain contact.
    @param cutFaces faces that lead to every part of `solidRef` that has been
           cut
    @param otherRef the other solid, as it was before the operation edited it
    */
    /// BORROW: `solidRef`: valid during the call.
    /// BORROW: `otherRef`: solid of the caller, read or edited in place.
    private static ArrayList<_PolyhedralBoundedSolidFace> shellsToKeep(
        int which, PolyhedralBoundedSolid solidRef,
        ArrayList<_PolyhedralBoundedSolidFace> cutFaces,
        PolyhedralBoundedSolid otherRef, int op)
    {
        ArrayList<_PolyhedralBoundedSolidFace> seeds =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        IdentityHashMap<_PolyhedralBoundedSolidFace, Boolean> reached =
            new IdentityHashMap<_PolyhedralBoundedSolidFace, Boolean>();
        PolyhedralBoundedSolidFaceGeometry[] otherFaces = null;
        int i;

        for ( i = 0; i < cutFaces.size(); i++ ) {
            flood(cutFaces.get(i), reached, null);
        }
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( reached.containsKey(faceRef) ) {
                continue;
            }
            ArrayList<_PolyhedralBoundedSolidFace> shell =
                new ArrayList<_PolyhedralBoundedSolidFace>();
            flood(faceRef, reached, shell);
            if ( otherFaces == null ) {
                otherFaces = PolyhedralBoundedSolidFaceGeometry.of(otherRef);
            }
            boolean inside = shellCountsAsInside(which, shell, otherRef,
                otherFaces, op);
            if ( _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(
                     which, inside, op) ) {
                seeds.add(faceRef);
                tracePipelineSummary("finish keeps a whole shell of " +
                    shell.size() + " faces, counted as " +
                    (inside ? "inside" : "outside") + " the other solid");
            }
        }
        return seeds;
    }

    /**
    A point away from the other surface decides. Only a shell that is all
    over the other surface is decided by the faces that they share.
    */
    /// BORROW: `otherRef`: valid during the call.
    private static boolean shellCountsAsInside(int which,
        ArrayList<_PolyhedralBoundedSolidFace> shell,
        PolyhedralBoundedSolid otherRef,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces, int op)
    {
        double tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        int sharedOrientation = 0;
        int i;

        for ( i = 0; i < shell.size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef = shell.get(i);
            Vector3Dd witness =
                _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    .faceInteriorWitness(faceRef);
            if ( witness == null ) {
                continue;
            }
            int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
                .classifyPointAgainstSolid(otherRef, otherFaces, witness,
                    tolerance);
            if ( status != Geometry.LIMIT ) {
                return status == Geometry.INSIDE;
            }
            if ( sharedOrientation == 0 ) {
                sharedOrientation = orientationOfSharedSurface(faceRef, witness,
                    otherRef, otherFaces);
            }
        }
        if ( sharedOrientation != 0 ) {
            return _PolyhedralBoundedSolidSetNeighborhoodClassifier
                .sharedSurfaceCountsAsInside(which, sharedOrientation > 0,
                    op);
        }
        throw new SolidOperationFailedException(
            "Boolean operation cannot tell on which side of the other solid " +
            "a shell of " + shell.size() + " faces lies");
    }

    /**
    1 or -1 when `point`, inside `faceRef`, is on a parallel face of `otherRef`
    with the same or the opposite normal; 0 when it is on none.
    */
    /// BORROW: `faceRef`, `otherRef`: valid during the call.
    private static int orientationOfSharedSurface(
        _PolyhedralBoundedSolidFace faceRef, Vector3Dd point,
        PolyhedralBoundedSolid otherRef,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces)
    {
        Vector3Dd normal = faceRef.getContainingPlane().getNormal();
        double tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        int i;

        for ( i = 0; i < otherFaces.length; i++ ) {
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this
            /// method.
            InfinitePlane planeRef = otherFaces[i].getPlane();
            if ( planeRef != null &&
                 Math.abs(planeRef.pointDistance(point)) <= tolerance &&
                 PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                     normal, planeRef.getNormal(), numericContext) &&
                 otherRef.getPolygonsList().get(i).testPointInside(point,
                     tolerance, planeRef) != Geometry.OUTSIDE ) {
                return normal.dotProduct(planeRef.getNormal()) > 0.0 ? 1 : -1;
            }
        }
        return 0;
    }

    //= Answer integration =================================================

    /**
    Answer of the operation when the surfaces of the solids do not cross
    ([MANT1988] Sec. 15.4): the shells of each one that the result takes.
    The solids must not have been edited.
    */
    /// BORROW: `solidARef`, `solidBRef`, `outResRef`: solid of the caller, read or edited in place.
    static void finishWithoutCurve(PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef, PolyhedralBoundedSolid outResRef, int op)
    {
        finish(solidARef, solidBRef, solidARef, solidBRef, outResRef, op,
            new _SetOperationContext(1.0));
    }

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalARef solid A before the operation edited it
    @param originalBRef solid B before the operation edited it
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `originalARef`, `originalBRef`, `outResRef`: solid of
    /// the caller, read or edited in place.
    static void finish(PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef, PolyhedralBoundedSolid originalARef,
        PolyhedralBoundedSolid originalBRef, PolyhedralBoundedSolid outResRef,
        int op, _SetOperationContext ctx)
    {
        ArrayList<_PolyhedralBoundedSolidFace> keptA =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        ArrayList<_PolyhedralBoundedSolidFace> keptB =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        ArrayList<_PolyhedralBoundedSolidFace> cutA =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        ArrayList<_PolyhedralBoundedSolidFace> cutB =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        int curves = ctx.getSonfa() == null ? 0 : ctx.getSonfa().size();
        int i;

        tracePipelineSummary("finish start op=" + op + " curves=" + curves);
        for ( i = 0; i < curves; i++ ) {
            keptA.add(openNullFace(_SetOperationCurveRay.A, inSolidARef,
                ctx.getSonfa().get(i), ctx, op, cutA));
            keptB.add(openNullFace(_SetOperationCurveRay.B, inSolidBRef,
                ctx.getSonfb().get(i), ctx, op, cutB));
        }

        // Shells that the curve does not reach are not connected to any
        // null face. Both lists are made before a solid is taken apart.
        ArrayList<_PolyhedralBoundedSolidFace> wholeShellsOfA = shellsToKeep(
            _SetOperationCurveRay.A, inSolidARef, cutA, originalBRef, op);
        ArrayList<_PolyhedralBoundedSolidFace> wholeShellsOfB = shellsToKeep(
            _SetOperationCurveRay.B, inSolidBRef, cutB, originalARef, op);

        if ( op == SUBTRACT ) {
            inSolidBRef.revert();
        }
        for ( i = 0; i < curves; i++ ) {
            movefac(keptA.get(i), outResRef);
            movefac(keptB.get(i), outResRef);
        }
        for ( i = 0; i < wholeShellsOfA.size(); i++ ) {
            movefac(wholeShellsOfA.get(i), outResRef);
        }
        for ( i = 0; i < wholeShellsOfB.size(); i++ ) {
            movefac(wholeShellsOfB.get(i), outResRef);
        }
        cleanup(outResRef);

        for ( i = 0; i < curves; i++ ) {
            glue(outResRef, keptA.get(i), keptB.get(i));
        }
        cleanup(outResRef);
        triangulateNonPlanarFaces(outResRef);
        PolyhedralBoundedSolidTopologyEditing.compactIds(outResRef);
        tracePipelineSummary(
            "finish end outRes faces=" + outResRef.getPolygonsList().size() +
            " edges=" + outResRef.getEdgesList().size() +
            " vertices=" + outResRef.getVerticesList().size());
    }

    /**
    Gives each copy of the curve in a null face a face of its own, which
    separates the parts of the solid on the two sides of the curve.
    @return the face of the part that the result takes
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// ARENA: `nullFaceRef`: face of the solid's `polygonsList`; released with the solid.
    /// ARENA (return): face of the solid's `polygonsList`; released with the solid.
    private static _PolyhedralBoundedSolidFace openNullFace(int which,
        PolyhedralBoundedSolid solidRef, _PolyhedralBoundedSolidFace nullFaceRef,
        _SetOperationContext ctx, int op,
        ArrayList<_PolyhedralBoundedSolidFace> cutFaces)
    {
        if ( nullFaceRef.getBoundariesList().size() != 2 ) {
            throw new SolidOperationFailedException(
                "Boolean operation: a null face has " +
                nullFaceRef.getBoundariesList().size() + " loops instead of 2");
        }
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace otherRef =
            PolyhedralBoundedSolidEulerOperators.lmfkrh(solidRef,
                nullFaceRef.getBoundariesList().get(1), solidRef.getMaxFaceId() + 1);
        boolean inside = ctx.getInsideByVertex().get(nullFaceRef.getBoundariesList().get(0)
            .getBoundaryStartHalfEdge().getStartingVertex()).booleanValue();

        cutFaces.add(nullFaceRef);
        cutFaces.add(otherRef);
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which,
            inside, op) ? nullFaceRef : otherRef;
    }

    /**
    Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
    The curve can pass more than once through a point, so the loops are
    matched by a segment and not by a vertex.
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// ARENA: `faceARef`: face of the solid's `polygonsList`; released with the solid.
    /// ARENA: `faceBRef`: face of `solidRef`; retired here, it can be read until the solid is
    /// released.
    private static void glue(PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceARef, _PolyhedralBoundedSolidFace faceBRef)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge h1Ref =
            faceARef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge startRef =
            faceBRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge h2Ref = startRef;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge h1nextRef;

        while ( !isSegmentOf(h1Ref, h2Ref.previous()) ) {
            h2Ref = h2Ref.next();
            if ( h2Ref == startRef ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two copies of the intersection " +
                    "curve do not match");
            }
        }
        if ( faceARef.getBoundariesList().get(0).getHalfEdgesList().size() !=
             faceBRef.getBoundariesList().get(0).getHalfEdgesList().size() ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the two copies of the intersection " +
                "curve have different lengths");
        }
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solidRef, faceARef, faceBRef);
        PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, h1Ref, h2Ref);
        PolyhedralBoundedSolidEulerOperators.lkev(solidRef, h1Ref.previous(),
            h2Ref.previous());
        while ( h1Ref.next() != h2Ref ) {
            h1nextRef = h1Ref.next();
            PolyhedralBoundedSolidEulerOperators.lmef(solidRef, h1Ref.next(),
                h1Ref.previous(), solidRef.getMaxFaceId() + 1);
            PolyhedralBoundedSolidEulerOperators.lkev(solidRef, h1Ref.next(),
                h1Ref.next().mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators.lkef(solidRef,
                h1Ref.mirrorHalfEdge(), h1Ref);
            h1Ref = h1nextRef;
        }
        PolyhedralBoundedSolidEulerOperators.lkef(solidRef, h1Ref.mirrorHalfEdge(),
            h1Ref);
    }

    /** True when `backRef` goes over the same segment as `heRef`, backwards. */
    /// BORROW: `heRef`, `backRef`: valid during the call.
    private static boolean isSegmentOf(_PolyhedralBoundedSolidHalfEdge heRef,
        _PolyhedralBoundedSolidHalfEdge backRef)
    {
        double tolerance = numericContext.bigEpsilon();

        return heRef.vertexPositionMatch(backRef.next(), tolerance) &&
            heRef.next().vertexPositionMatch(backRef, tolerance);
    }
}
