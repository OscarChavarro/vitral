package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
    private final PolyhedralBoundedSolid solid;
    private final _PolyhedralBoundedSolidFace face;
    private final PolyhedralBoundedSolidNumericPolicy.ToleranceContext
        numericContext;
    private final Vector3Dd normal;

    private _PolyhedralBoundedSolidFaceTriangulator(
        PolyhedralBoundedSolid solid, _PolyhedralBoundedSolidFace face)
    {
        this.solid = solid;
        this.face = face;
        numericContext = PolyhedralBoundedSolidNumericPolicy.forFace(face);
        normal = meanNormal(face.getBoundariesList().get(0));
    }

    /**
    Divides the face.
    @return the number of faces added; the face may keep more than three
    vertices when its boundary crosses itself in the projection
    */
    static int triangulate(PolyhedralBoundedSolid solid,
        _PolyhedralBoundedSolidFace face)
    {
        _PolyhedralBoundedSolidFaceTriangulator triangulator =
            new _PolyhedralBoundedSolidFaceTriangulator(solid, face);

        if ( triangulator.normal == null || !triangulator.joinRings() ) {
            return 0;
        }
        return triangulator.cutEars();
    }

    /** Unit vector of the area of the loop (Newell), null without area. */
    private static Vector3Dd meanNormal(_PolyhedralBoundedSolidLoop loop)
    {
        Vector3Dd origin = loop.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
        Vector3Dd area = new Vector3Dd(0, 0, 0);
        _PolyhedralBoundedSolidHalfEdge he = loop.getBoundaryStartHalfEdge();

        do {
            area = area.add(position(he).subtract(origin).crossProduct(
                position(he.next()).subtract(origin)));
            he = he.next();
        } while ( he != loop.getBoundaryStartHalfEdge() );
        return area.length() > 0.0 ?
            area.multiply(1.0 / area.length()) : null;
    }

    private static Vector3Dd position(_PolyhedralBoundedSolidHalfEdge he)
    {
        return he.getStartingVertex().getPosition();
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
        while ( face.getBoundariesList().size() > 1 ) {
            _PolyhedralBoundedSolidHalfEdge bestOuter = null;
            _PolyhedralBoundedSolidHalfEdge bestInner = null;
            double best = Double.MAX_VALUE;
            _PolyhedralBoundedSolidLoop outerLoop =
                face.getBoundariesList().get(0);
            int i;
            int j;
            int k;

            for ( i = 1; i < face.getBoundariesList().size(); i++ ) {
                _PolyhedralBoundedSolidLoop ring = face.getBoundariesList().get(i);
                for ( j = 0; j < outerLoop.getHalfEdgesList().size(); j++ ) {
                    for ( k = 0; k < ring.getHalfEdgesList().size(); k++ ) {
                        _PolyhedralBoundedSolidHalfEdge outer =
                            outerLoop.getHalfEdgesList().get(j);
                        _PolyhedralBoundedSolidHalfEdge inner =
                            ring.getHalfEdgesList().get(k);
                        double length = position(outer).subtract(
                            position(inner)).length();
                        if ( length < best && pointsInside(outer,
                                 position(inner)) &&
                             isFree(outer, inner) ) {
                            best = length;
                            bestOuter = outer;
                            bestInner = inner;
                        }
                    }
                }
            }
            if ( bestOuter == null ) {
                return false;
            }
            PolyhedralBoundedSolidEulerOperators.lmekr(solid, bestOuter,
                bestInner);
        }
        return true;
    }

    /** True when `target` is in the angle of the loop at the start of `he`. */
    private boolean pointsInside(_PolyhedralBoundedSolidHalfEdge he,
        Vector3Dd target)
    {
        Vector3Dd before = position(he.previous());
        Vector3Dd corner = position(he);
        Vector3Dd after = position(he.next());
        boolean leftOfAfter = turn(corner, after, target) > 0.0;
        boolean leftOfBefore = turn(before, corner, target) > 0.0;

        return turn(before, corner, after) >= 0.0 ?
            leftOfAfter && leftOfBefore : leftOfAfter || leftOfBefore;
    }

    /** True when no edge of the face touches the segment between two ends. */
    private boolean isFree(_PolyhedralBoundedSolidHalfEdge outer,
        _PolyhedralBoundedSolidHalfEdge inner)
    {
        Vector3Dd a = position(outer);
        Vector3Dd b = position(inner);
        int i;
        int j;

        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            for ( j = 0; j < loop.getHalfEdgesList().size(); j++ ) {
                _PolyhedralBoundedSolidHalfEdge he =
                    loop.getHalfEdgesList().get(j);
                if ( isEnd(he, outer, inner) ||
                     isEnd(he.next(), outer, inner) ) {
                    continue;
                }
                Vector3Dd c = position(he);
                Vector3Dd d = position(he.next());
                if ( turn(a, b, c) * turn(a, b, d) <= 0.0 &&
                     turn(c, d, a) * turn(c, d, b) <= 0.0 ) {
                    return false;
                }
            }
        }
        return true;
    }

    private static boolean isEnd(_PolyhedralBoundedSolidHalfEdge he,
        _PolyhedralBoundedSolidHalfEdge outer,
        _PolyhedralBoundedSolidHalfEdge inner)
    {
        return he.getStartingVertex() == outer.getStartingVertex() ||
            he.getStartingVertex() == inner.getStartingVertex();
    }

    //= Ears =================================================================

    private int cutEars()
    {
        _PolyhedralBoundedSolidHalfEdge start =
            face.getBoundariesList().get(0).getBoundaryStartHalfEdge();
        int added = 0;

        while ( start.getParentLoop().getHalfEdgesList().size() > 3 ) {
            _PolyhedralBoundedSolidHalfEdge ear = findEar(start);
            if ( ear == null ) {
                return added;
            }
            _PolyhedralBoundedSolidHalfEdge next = ear.next();
            if ( PolyhedralBoundedSolidEulerOperators.lmef(solid, next,
                     ear.previous(), solid.getMaxFaceId() + 1) == null ) {
                return added;
            }
            added++;
            start = next;
        }
        return added;
    }

    /**
    The first ear whose triangle has well separated sides, or else the one
    with the widest angle. The triangle of an ear is inside the face.
    */
    private _PolyhedralBoundedSolidHalfEdge findEar(
        _PolyhedralBoundedSolidHalfEdge start)
    {
        _PolyhedralBoundedSolidHalfEdge he = start;
        _PolyhedralBoundedSolidHalfEdge best = null;
        double bestSine = 0.0;

        do {
            double sine = sineOfEar(he);
            if ( sine > bestSine && isEmpty(he) ) {
                if ( sine > numericContext.unitVectorTolerance() * 10.0 ) {
                    return he;
                }
                bestSine = sine;
                best = he;
            }
            he = he.next();
        } while ( he != start );
        return best;
    }

    /** Sine of the smallest angle of the ear, 0 when it is not convex. */
    private double sineOfEar(_PolyhedralBoundedSolidHalfEdge he)
    {
        Vector3Dd a = position(he.previous());
        Vector3Dd b = position(he);
        Vector3Dd c = position(he.next());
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
    private boolean isEmpty(_PolyhedralBoundedSolidHalfEdge ear)
    {
        _PolyhedralBoundedSolidHalfEdge previous = ear.previous();
        _PolyhedralBoundedSolidHalfEdge next = ear.next();
        _PolyhedralBoundedSolidHalfEdge he = next.next();

        for ( ; he != previous; he = he.next() ) {
            if ( he.getStartingVertex() != previous.getStartingVertex() &&
                 he.getStartingVertex() != ear.getStartingVertex() &&
                 he.getStartingVertex() != next.getStartingVertex() &&
                 isLeftOrOn(previous, ear, he) && isLeftOrOn(ear, next, he) &&
                 isLeftOrOn(next, previous, he) ) {
                return false;
            }
        }
        return true;
    }

    private boolean isLeftOrOn(_PolyhedralBoundedSolidHalfEdge a,
        _PolyhedralBoundedSolidHalfEdge b, _PolyhedralBoundedSolidHalfEdge p)
    {
        return turn(position(a), position(b), position(p)) >=
            -numericContext.epsilon() *
            position(b).subtract(position(a)).length();
    }
}
