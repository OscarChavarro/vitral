package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

/**
Divides one face of a solid in triangles with Euler operators, without new
vertices. It is for faces whose vertices are not on one plane: everything
is decided on their projection along the mean normal of the face. The rings
are joined to the outer loop with an edge first, and then the ears are cut
off one by one.
*/
final class _PolyhedralBoundedSolidFaceTriangulator
{
    /// BORROW: solid of the caller, edited in place; must outlive this object.
    private final PolyhedralBoundedSolid solidRef;
    /// ARENA: face of the solid's `polygonsList`; released with the solid.
    private final _PolyhedralBoundedSolidFace faceRef;
    private final PolyhedralBoundedSolidNumericPolicy.ToleranceContext
        numericContext;
    private final Vector3Dd normal;

    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private _PolyhedralBoundedSolidFaceTriangulator(
        PolyhedralBoundedSolid solidRef, _PolyhedralBoundedSolidFace faceRef)
    {
        this.solidRef = solidRef;
        this.faceRef = faceRef;
        numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(faceRef);
        normal = meanNormal(faceRef.getBoundariesList().get(0));
    }

    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    /// BORROW: `solidRef`: solid of the caller, read or edited in place.
    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    static int triangulate(PolyhedralBoundedSolid solidRef,
        _PolyhedralBoundedSolidFace faceRef)
    {
        _PolyhedralBoundedSolidFaceTriangulator triangulator =
            new _PolyhedralBoundedSolidFaceTriangulator(solidRef, faceRef);

        if ( triangulator.normal == null || !triangulator.joinRings() ) {
            return 0;
        }
        return triangulator.cutEars();
    }

    /** Unit vector of the area of the loop (Newell), null without area. */
    /// BORROW: `loopRef`: valid during the call.
    private static Vector3Dd meanNormal(_PolyhedralBoundedSolidLoop loopRef)
    {
        Vector3Dd origin = loopRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
        Vector3Dd area = new Vector3Dd(0, 0, 0);
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getBoundaryStartHalfEdge();

        do {
            area = area.add(position(heRef).subtract(origin).crossProduct(
                position(heRef.next()).subtract(origin)));
            heRef = heRef.next();
        } while ( heRef != loopRef.getBoundaryStartHalfEdge() );
        return area.length() > 0.0 ?
            area.multiply(1.0 / area.length()) : null;
    }

    /// BORROW: `heRef`: valid during the call.
    private static Vector3Dd position(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        return heRef.getStartingVertex().getPosition();
    }

    /** Twice the area of the projected triangle, positive on the left. */
    private double turn(Vector3Dd a, Vector3Dd b, Vector3Dd c)
    {
        return b.subtract(a).crossProduct(c.subtract(a)).dotProduct(normal);
    }

    //= Rings ================================================================

    /** Joins each ring with the outer loop by the shortest free segment. */
    private boolean joinRings()
    {
        while ( faceRef.getBoundariesList().size() > 1 ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge bestOuterRef = null;
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge bestInnerRef = null;
            double best = Double.MAX_VALUE;
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop outerLoopRef =
                faceRef.getBoundariesList().get(0);
            int i;
            int j;
            int k;

            for ( i = 1; i < faceRef.getBoundariesList().size(); i++ ) {
                /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                _PolyhedralBoundedSolidLoop ringRef = faceRef.getBoundariesList().get(i);
                for ( j = 0; j < outerLoopRef.getHalfEdgesList().size(); j++ ) {
                    for ( k = 0; k < ringRef.getHalfEdgesList().size(); k++ ) {
                        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the
                        /// solid.
                        _PolyhedralBoundedSolidHalfEdge outerRef =
                            outerLoopRef.getHalfEdgesList().get(j);
                        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the
                        /// solid.
                        _PolyhedralBoundedSolidHalfEdge innerRef =
                            ringRef.getHalfEdgesList().get(k);
                        double length = position(outerRef).subtract(
                            position(innerRef)).length();
                        if ( length < best && pointsInside(outerRef,
                                 position(innerRef)) &&
                             isFree(outerRef, innerRef) ) {
                            best = length;
                            bestOuterRef = outerRef;
                            bestInnerRef = innerRef;
                        }
                    }
                }
            }
            if ( bestOuterRef == null ) {
                return false;
            }
            PolyhedralBoundedSolidEulerOperators.lmekr(solidRef, bestOuterRef,
                bestInnerRef);
        }
        return true;
    }

    /** True when `target` is in the angle of the loop at the start of `heRef`. */
    /// BORROW: `heRef`: valid during the call.
    private boolean pointsInside(_PolyhedralBoundedSolidHalfEdge heRef,
        Vector3Dd target)
    {
        Vector3Dd before = position(heRef.previous());
        Vector3Dd corner = position(heRef);
        Vector3Dd after = position(heRef.next());
        boolean leftOfAfter = turn(corner, after, target) > 0.0;
        boolean leftOfBefore = turn(before, corner, target) > 0.0;

        return turn(before, corner, after) >= 0.0 ?
            leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
    }

    /** True when no edge of the face touches the segment between two ends. */
    /// BORROW: `outerRef`, `innerRef`: valid during the call.
    private boolean isFree(_PolyhedralBoundedSolidHalfEdge outerRef,
        _PolyhedralBoundedSolidHalfEdge innerRef)
    {
        Vector3Dd a = position(outerRef);
        Vector3Dd b = position(innerRef);
        int i;
        int j;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            for ( j = 0; j < loopRef.getHalfEdgesList().size(); j++ ) {
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge heRef =
                    loopRef.getHalfEdgesList().get(j);
                if ( isEnd(heRef, outerRef, innerRef) ||
                     isEnd(heRef.next(), outerRef, innerRef) ) {
                    continue;
                }
                Vector3Dd c = position(heRef);
                Vector3Dd d = position(heRef.next());
                if ( turn(a, b, c) * turn(a, b, d) <= 0.0 &&
                     turn(c, d, a) * turn(c, d, b) <= 0.0 ) {
                    return false;
                }
            }
        }
        return true;
    }

    /// BORROW: `heRef`, `outerRef`, `innerRef`: valid during the call.
    private static boolean isEnd(_PolyhedralBoundedSolidHalfEdge heRef,
        _PolyhedralBoundedSolidHalfEdge outerRef,
        _PolyhedralBoundedSolidHalfEdge innerRef)
    {
        return heRef.getStartingVertex() == outerRef.getStartingVertex() ||
            heRef.getStartingVertex() == innerRef.getStartingVertex();
    }

    //= Ears =================================================================

    private int cutEars()
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge startRef =
            faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        int added = 0;

        while ( startRef.getParentLoop().getHalfEdgesList().size() > 3 ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge earRef = findEar(startRef);
            if ( earRef == null ) {
                return added;
            }
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge nextRef = earRef.next();
            if ( PolyhedralBoundedSolidEulerOperators.lmef(solidRef, nextRef,
                     earRef.previous(), solidRef.getMaxFaceId() + 1) == null ) {
                return added;
            }
            added++;
            startRef = nextRef;
        }
        return added;
    }

    /**
    The first ear whose triangle has well separated sides, or else the one
    with the widest angle. The triangle of an ear is inside the face.
    */
    /// ARENA: `startRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    /// ARENA (return): half-edge of the `halfEdgesList` of its loop; released with the solid.
    private _PolyhedralBoundedSolidHalfEdge findEar(
        _PolyhedralBoundedSolidHalfEdge startRef)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef = startRef;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge bestRef = null;
        double bestSine = 0.0;

        do {
            double sine = sineOfEar(heRef);
            if ( sine > bestSine && isEmpty(heRef) ) {
                if ( sine > numericContext.unitVectorTolerance() * 10.0 ) {
                    return heRef;
                }
                bestSine = sine;
                bestRef = heRef;
            }
            heRef = heRef.next();
        } while ( heRef != startRef );
        return bestRef;
    }

    /** Sine of the smallest angle of the ear, 0 when it is not convex. */
    /// BORROW: `heRef`: valid during the call.
    private double sineOfEar(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        Vector3Dd a = position(heRef.previous());
        Vector3Dd b = position(heRef);
        Vector3Dd c = position(heRef.next());
        double area = turn(a, b, c);
        double ab = b.subtract(a).length();
        double bc = c.subtract(b).length();
        double ca = a.subtract(c).length();

        if ( area <= 0.0 || ab <= numericContext.epsilon() ||
             bc <= numericContext.epsilon() ||
             ca <= numericContext.epsilon() ) {
            return 0.0;
        }
        return area / Math.max(ab * bc, Math.max(bc * ca, ca * ab));
    }

    /** True when no other vertex of the loop is in the triangle. */
    /// BORROW: `earRef`: valid during the call.
    private boolean isEmpty(_PolyhedralBoundedSolidHalfEdge earRef)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge previousRef = earRef.previous();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge nextRef = earRef.next();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef = nextRef.next();

        for ( ; heRef != previousRef; heRef = heRef.next() ) {
            if ( heRef.getStartingVertex() != previousRef.getStartingVertex() &&
                 heRef.getStartingVertex() != earRef.getStartingVertex() &&
                 heRef.getStartingVertex() != nextRef.getStartingVertex() &&
                 isLeftOrOn(previousRef, earRef, heRef) && isLeftOrOn(earRef, nextRef, heRef) &&
                 isLeftOrOn(nextRef, previousRef, heRef) ) {
                return false;
            }
        }
        return true;
    }

    /// BORROW: `aRef`, `bRef`, `pRef`: valid during the call.
    private boolean isLeftOrOn(_PolyhedralBoundedSolidHalfEdge aRef,
        _PolyhedralBoundedSolidHalfEdge bRef, _PolyhedralBoundedSolidHalfEdge pRef)
    {
        return turn(position(aRef), position(bRef), position(pRef)) >=
            -numericContext.epsilon() *
            position(bRef).subtract(position(aRef)).length();
    }
}
