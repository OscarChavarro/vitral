//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import java.util.ArrayList;
import java.util.IdentityHashMap;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    static void triangulateNonPlanarFaces(PolyhedralBoundedSolid solid)
    {
        int i;
        int safetyCount;
        int maxIterations;
        int initialCount;

        lastTriangulatedFaceCount.get()[0] = 0;
        i = 0;
        safetyCount = 0;
        initialCount = solid.getPolygonsList().size();
        maxIterations = 50 * (initialCount + 1);
        while ( i < solid.getPolygonsList().size() &&
                safetyCount < maxIterations ) {
            _PolyhedralBoundedSolidFace face;
            int loopSize;

            safetyCount++;
            face = solid.getPolygonsList().get(i);
            if ( PolyhedralBoundedSolidGeometricValidator.
                    validateFaceIsPlanar(face) ) {
                i++;
                continue;
            }
            loopSize = face.getBoundariesList().get(0).getHalfEdgesList().size();
            if ( face.getBoundariesList().size() == 1 && loopSize <= 3 ) {
                // Degenerate or collinear small face.
                _PolyhedralBoundedSolidLoop loop0 =
                    face.getBoundariesList().get(0);
                // §9.5-degenerate: size-1 self-referential face with orphaned
                // mirror cannot be killed via lkef. Prune it directly — the
                // edge is dangling (mirror has no parentLoop) so removing the
                // face and edge is safe and leaves the solid consistent.
                if ( loopSize == 1 &&
                     loop0.getHalfEdgesList().get(0) != null &&
                     loop0.getHalfEdgesList().get(0).next() ==
                         loop0.getHalfEdgesList().get(0) ) {
                    _PolyhedralBoundedSolidHalfEdge h0 =
                        loop0.getHalfEdgesList().get(0);
                    if ( h0.mirrorHalfEdge() == null ||
                         h0.mirrorHalfEdge().getParentLoop() == null ) {
                        solid.getPolygonsList().remove(i);
                        if ( h0.getParentEdge() != null ) {
                            int edgeIdx;
                            for ( edgeIdx = 0;
                                  edgeIdx < solid.getEdgesList().size();
                                  edgeIdx++ ) {
                                if ( solid.getEdgesList().get(edgeIdx) ==
                                     h0.getParentEdge() ) {
                                    solid.getEdgesList().remove(edgeIdx);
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
                for ( k = 0; k < loop0.getHalfEdgesList().size(); k++ ) {
                    _PolyhedralBoundedSolidHalfEdge h =
                        loop0.getHalfEdgesList().get(k);
                    if ( h != null &&
                         h.mirrorHalfEdge() != null &&
                         h.mirrorHalfEdge().getParentLoop() != null &&
                         h.mirrorHalfEdge().getParentLoop().getParentFace() != face ) {
                        PolyhedralBoundedSolidEulerOperators.lkef(
                            solid, h.mirrorHalfEdge(), h);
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
                _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid,
                    face);
            i++;
        }
    }

    /** Adds to `reached` every face connected to `seed` through edges. */
    private static void flood(_PolyhedralBoundedSolidFace seed,
        IdentityHashMap<_PolyhedralBoundedSolidFace, Boolean>
            reached,
        ArrayList<_PolyhedralBoundedSolidFace> component)
    {
        ArrayList<_PolyhedralBoundedSolidFace> pending =
            new ArrayList<_PolyhedralBoundedSolidFace>();
        int i;

        if ( seed == null || reached.containsKey(seed) ) {
            return;
        }
        reached.put(seed, Boolean.TRUE);
        pending.add(seed);
        while ( !pending.isEmpty() ) {
            _PolyhedralBoundedSolidFace face =
                pending.remove(pending.size() - 1);
            if ( component != null ) {
                component.add(face);
            }
            for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
                _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
                _PolyhedralBoundedSolidHalfEdge start =
                    loop.getBoundaryStartHalfEdge();
                _PolyhedralBoundedSolidHalfEdge he = start;
                int guard = loop.getHalfEdgesList().size();
                if ( start == null ) {
                    continue;
                }
                do {
                    _PolyhedralBoundedSolidHalfEdge mate =
                        he.mirrorHalfEdge();
                    if ( mate != null && mate.getParentLoop() != null &&
                         mate.getParentLoop().getParentFace() != null &&
                         !reached.containsKey(mate.getParentLoop().getParentFace()) ) {
                        reached.put(mate.getParentLoop().getParentFace(), Boolean.TRUE);
                        pending.add(mate.getParentLoop().getParentFace());
                    }
                    he = he.next();
                    guard--;
                } while ( he != null && he != start && guard >= 0 );
            }
        }
    }

    //= Shells that the curve does not cut =================================

    /**
    One face of every shell of `solid` that no cut reaches and that the
    result takes. The whole shell is on the same side of `other`: the one of
    any of its points that is not a plain contact.
    @param cutFaces faces that lead to every part of `solid` that has been
           cut
    @param other the other solid, as it was before the operation edited it
    */
    private static ArrayList<_PolyhedralBoundedSolidFace> shellsToKeep(
        int which, PolyhedralBoundedSolid solid,
        ArrayList<_PolyhedralBoundedSolidFace> cutFaces,
        PolyhedralBoundedSolid other, int op)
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
        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( reached.containsKey(face) ) {
                continue;
            }
            ArrayList<_PolyhedralBoundedSolidFace> shell =
                new ArrayList<_PolyhedralBoundedSolidFace>();
            flood(face, reached, shell);
            if ( otherFaces == null ) {
                otherFaces = PolyhedralBoundedSolidFaceGeometry.of(other);
            }
            boolean inside = shellCountsAsInside(which, shell, other,
                otherFaces, op);
            if ( _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(
                     which, inside, op) ) {
                seeds.add(face);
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
    private static boolean shellCountsAsInside(int which,
        ArrayList<_PolyhedralBoundedSolidFace> shell,
        PolyhedralBoundedSolid other,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces, int op)
    {
        double tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        int sharedOrientation = 0;
        int i;

        for ( i = 0; i < shell.size(); i++ ) {
            _PolyhedralBoundedSolidFace face = shell.get(i);
            Vector3Dd witness =
                _PolyhedralBoundedSolidSetNonIntersectingClassifier
                    .faceInteriorWitness(face);
            if ( witness == null ) {
                continue;
            }
            int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
                .classifyPointAgainstSolid(other, otherFaces, witness,
                    tolerance);
            if ( status != Geometry.LIMIT ) {
                return status == Geometry.INSIDE;
            }
            if ( sharedOrientation == 0 ) {
                sharedOrientation = orientationOfSharedSurface(face, witness,
                    other, otherFaces);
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
    1 or -1 when `point`, inside `face`, is on a parallel face of `other`
    with the same or the opposite normal; 0 when it is on none.
    */
    private static int orientationOfSharedSurface(
        _PolyhedralBoundedSolidFace face, Vector3Dd point,
        PolyhedralBoundedSolid other,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces)
    {
        Vector3Dd normal = face.getContainingPlane().getNormal();
        double tolerance = _PolyhedralBoundedSolidSetIntersector.reach(1.0);
        int i;

        for ( i = 0; i < otherFaces.length; i++ ) {
            InfinitePlane plane = otherFaces[i].getPlane();
            if ( plane != null &&
                 Math.abs(plane.pointDistance(point)) <= tolerance &&
                 PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                     normal, plane.getNormal(), numericContext) &&
                 other.getPolygonsList().get(i).testPointInside(point,
                     tolerance, plane) != Geometry.OUTSIDE ) {
                return normal.dotProduct(plane.getNormal()) > 0.0 ? 1 : -1;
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
    static void finishWithoutCurve(PolyhedralBoundedSolid solidA,
        PolyhedralBoundedSolid solidB, PolyhedralBoundedSolid outRes, int op)
    {
        finish(solidA, solidB, solidA, solidB, outRes, op,
            new _SetOperationContext(1.0));
    }

    /**
    Answer integrator for the set operations ([MANT1988] Program 15.15):
    separates the solids along the null faces left by connect, takes from
    each one the parts that belong to the result and glues them.
    @param originalA solid A before the operation edited it
    @param originalB solid B before the operation edited it
    */
    static void finish(PolyhedralBoundedSolid inSolidA,
        PolyhedralBoundedSolid inSolidB, PolyhedralBoundedSolid originalA,
        PolyhedralBoundedSolid originalB, PolyhedralBoundedSolid outRes,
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
            keptA.add(openNullFace(_SetOperationCurveRay.A, inSolidA,
                ctx.getSonfa().get(i), ctx, op, cutA));
            keptB.add(openNullFace(_SetOperationCurveRay.B, inSolidB,
                ctx.getSonfb().get(i), ctx, op, cutB));
        }

        // Shells that the curve does not reach are not connected to any
        // null face. Both lists are made before a solid is taken apart.
        ArrayList<_PolyhedralBoundedSolidFace> wholeShellsOfA = shellsToKeep(
            _SetOperationCurveRay.A, inSolidA, cutA, originalB, op);
        ArrayList<_PolyhedralBoundedSolidFace> wholeShellsOfB = shellsToKeep(
            _SetOperationCurveRay.B, inSolidB, cutB, originalA, op);

        if ( op == SUBTRACT ) {
            inSolidB.revert();
        }
        for ( i = 0; i < curves; i++ ) {
            movefac(keptA.get(i), outRes);
            movefac(keptB.get(i), outRes);
        }
        for ( i = 0; i < wholeShellsOfA.size(); i++ ) {
            movefac(wholeShellsOfA.get(i), outRes);
        }
        for ( i = 0; i < wholeShellsOfB.size(); i++ ) {
            movefac(wholeShellsOfB.get(i), outRes);
        }
        cleanup(outRes);

        for ( i = 0; i < curves; i++ ) {
            glue(outRes, keptA.get(i), keptB.get(i));
        }
        cleanup(outRes);
        triangulateNonPlanarFaces(outRes);
        PolyhedralBoundedSolidTopologyEditing.compactIds(outRes);
        tracePipelineSummary(
            "finish end outRes faces=" + outRes.getPolygonsList().size() +
            " edges=" + outRes.getEdgesList().size() +
            " vertices=" + outRes.getVerticesList().size());
    }

    /**
    Gives each copy of the curve in a null face a face of its own, which
    separates the parts of the solid on the two sides of the curve.
    @return the face of the part that the result takes
    */
    private static _PolyhedralBoundedSolidFace openNullFace(int which,
        PolyhedralBoundedSolid solid, _PolyhedralBoundedSolidFace nullFace,
        _SetOperationContext ctx, int op,
        ArrayList<_PolyhedralBoundedSolidFace> cutFaces)
    {
        if ( nullFace.getBoundariesList().size() != 2 ) {
            throw new SolidOperationFailedException(
                "Boolean operation: a null face has " +
                nullFace.getBoundariesList().size() + " loops instead of 2");
        }
        _PolyhedralBoundedSolidFace other =
            PolyhedralBoundedSolidEulerOperators.lmfkrh(solid,
                nullFace.getBoundariesList().get(1), solid.getMaxFaceId() + 1);
        boolean inside = ctx.getInsideByVertex().get(nullFace.getBoundariesList().get(0)
            .getBoundaryStartHalfEdge().getStartingVertex()).booleanValue();

        cutFaces.add(nullFace);
        cutFaces.add(other);
        return _PolyhedralBoundedSolidSetNeighborhoodClassifier.isKept(which,
            inside, op) ? nullFace : other;
    }

    /**
    Glues the two copies of the curve ([MANT1988] Programs 12.9 and 15.15).
    The curve can pass more than once through a point, so the loops are
    matched by a segment and not by a vertex.
    */
    private static void glue(PolyhedralBoundedSolid solid,
        _PolyhedralBoundedSolidFace faceA, _PolyhedralBoundedSolidFace faceB)
    {
        _PolyhedralBoundedSolidHalfEdge h1 =
            faceA.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge start =
            faceB.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge h2 = start;
        _PolyhedralBoundedSolidHalfEdge h1next;

        while ( !isSegmentOf(h1, h2.previous()) ) {
            h2 = h2.next();
            if ( h2 == start ) {
                throw new SolidOperationFailedException(
                    "Boolean operation: the two copies of the intersection " +
                    "curve do not match");
            }
        }
        if ( faceA.getBoundariesList().get(0).getHalfEdgesList().size() !=
             faceB.getBoundariesList().get(0).getHalfEdgesList().size() ) {
            throw new SolidOperationFailedException(
                "Boolean operation: the two copies of the intersection " +
                "curve have different lengths");
        }
        PolyhedralBoundedSolidEulerOperators.lkfmrh(solid, faceA, faceB);
        PolyhedralBoundedSolidEulerOperators.lmekr(solid, h1, h2);
        PolyhedralBoundedSolidEulerOperators.lkev(solid, h1.previous(),
            h2.previous());
        while ( h1.next() != h2 ) {
            h1next = h1.next();
            PolyhedralBoundedSolidEulerOperators.lmef(solid, h1.next(),
                h1.previous(), solid.getMaxFaceId() + 1);
            PolyhedralBoundedSolidEulerOperators.lkev(solid, h1.next(),
                h1.next().mirrorHalfEdge());
            PolyhedralBoundedSolidEulerOperators.lkef(solid,
                h1.mirrorHalfEdge(), h1);
            h1 = h1next;
        }
        PolyhedralBoundedSolidEulerOperators.lkef(solid, h1.mirrorHalfEdge(),
            h1);
    }

    /** True when `back` goes over the same segment as `he`, backwards. */
    private static boolean isSegmentOf(_PolyhedralBoundedSolidHalfEdge he,
        _PolyhedralBoundedSolidHalfEdge back)
    {
        double tolerance = numericContext.bigEpsilon();

        return he.vertexPositionMatch(back.next(), tolerance) &&
            he.next().vertexPositionMatch(back, tolerance);
    }
}
