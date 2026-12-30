//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFaceGeometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

/**
Decides whether the interiors of two solids overlap: whether some point is
strictly inside both. The "this result cannot be empty" guard of `setOp`
rests on this decision ([MANT1988] 15.4, problem 15.1).

<p>The decision follows from the boundaries, with no sampling of space
(plan-stage11 Phase D). If the interiors overlap in a region R, the
boundary of R is made of pieces of the two boundaries, so one of these
holds, and each of them is enough:</p>
<ul>
<li>part of a face of one solid is strictly inside the other;</li>
<li>a face of one lies on a face of the other with the material of both on
    the same side (then the points just under the shared part are inside
    both).</li>
</ul>

<p>Each face F of one solid is therefore cut by everything of the other
solid Y that meets its plane: the segments where the faces of Y cross that
plane and the edges of Y that lie in it. Together with the edges of F
these segments divide F into cells, and inside one cell the answer to "is
this point inside Y" does not change. Every cell has one of those segments
on its border, so a point beside the middle of every piece of every
segment, on both sides, visits every cell. When such a point is inside Y
or on its boundary, the point just under it, inside the solid of F, is
tried: if it is inside both solids it is the witness. The answer is true
only with a witness in hand.</p>

<p>The points stand at 4 tolerances from the segments and from the face,
so an overlap thinner than about 5 tolerances is not seen: at that size
the two boundaries are the same surface for the kernel, and the pair is
a contact.</p>

<p>It replaced a test by sampling: 27 probes in the common bounding box,
then a grid built from the vertex coordinates of both solids. That test
missed overlaps that fell between the samples (two prisms with coplanar
ends overlapping in a corner, PolyhedralBoundedSolidInteriorOverlapTest) and its cost
grew with the cube of the number of vertices.</p>
*/
final class _PolyhedralBoundedSolidInteriorOverlap
    extends _PolyhedralBoundedSolidOperator
{
    /** Distance of the probe points from the cutting segments, in tolerances. */
    private static final double CLEARANCE_IN_TOLERANCES = 4.0;

    private _PolyhedralBoundedSolidInteriorOverlap()
    {
    }

    /** A segment in the plane of the face being cut, in plane coordinates. */
    private static final class Cut
    {
        private final double startX;
        private final double startY;
        private final double endX;
        private final double endY;

        Cut(double startX, double startY, double endX, double endY)
        {
            this.startX = startX;
            this.startY = startY;
            this.endX = endX;
            this.endY = endY;
        }

        double getStartX()
        {
            return startX;
        }

        double getStartY()
        {
            return startY;
        }

        double getEndX()
        {
            return endX;
        }

        double getEndY()
        {
            return endY;
        }
    }

    /**
    True when some point is strictly inside both solids. The numeric
    context must be the one of the pair (the caller sets it).
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    static boolean interiorsOverlap(PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef)
    {
        if ( solidARef == null || solidBRef == null ||
             solidARef.getPolygonsList().size() < 1 ||
             solidBRef.getPolygonsList().size() < 1 ) {
            return false;
        }
        double eps = numericContext.bigEpsilon();
        double[] a = solidARef.getMinMax();
        double[] b = solidBRef.getMinMax();
        int axis;

        for ( axis = 0; axis < 3; axis++ ) {
            if ( Math.min(a[axis + 3], b[axis + 3]) -
                 Math.max(a[axis], b[axis]) <= eps ) {
                return false;
            }
        }

        PolyhedralBoundedSolidFaceGeometry[] facesA =
            PolyhedralBoundedSolidFaceGeometry.of(solidARef);
        PolyhedralBoundedSolidFaceGeometry[] facesB =
            PolyhedralBoundedSolidFaceGeometry.of(solidBRef);

        return someFaceCellIsInside(solidARef, facesA, solidBRef, facesB) ||
            someFaceCellIsInside(solidBRef, facesB, solidARef, facesA);
    }

    /// BORROW: `solidRef`, `otherRef`: valid during the call.
    private static boolean someFaceCellIsInside(PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidFaceGeometry[] faces,
        PolyhedralBoundedSolid otherRef,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces)
    {
        double eps = numericContext.bigEpsilon();
        int i;
        int j;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this
            /// method.
            InfinitePlane planeRef = faces[i].getPlane();
            if ( planeRef == null ) {
                continue;
            }
            Vector3Dd normal = unit(planeRef.getNormal());
            Vector3Dd origin = firstVertex(faceRef);
            if ( normal == null || origin == null ) {
                continue;
            }
            Vector3Dd u = inPlaneAxis(normal);
            Vector3Dd v = normal.crossProduct(u);
            ArrayList<Cut> cuts = new ArrayList<Cut>();

            addEdges(faceRef, origin, u, v, cuts);
            for ( j = 0; j < otherRef.getPolygonsList().size(); j++ ) {
                if ( otherFaces[j].getPlane() == null ||
                     faces[i].boxSeparatedFrom(otherFaces[j], eps) ) {
                    continue;
                }
                addCutsOfFace(planeRef, normal, origin, u, v,
                    otherRef.getPolygonsList().get(j), otherFaces[j].getPlane(),
                    cuts);
            }
            if ( someCellIsInside(faceRef, planeRef, normal, origin, u, v, cuts,
                     solidRef, faces, otherRef, otherFaces) ) {
                return true;
            }
        }
        return false;
    }

    /** The edges of every loop of `faceRef`, as cuts. */
    /// BORROW: `faceRef`: valid during the call.
    private static void addEdges(_PolyhedralBoundedSolidFace faceRef,
        Vector3Dd origin, Vector3Dd u, Vector3Dd v, ArrayList<Cut> cuts)
    {
        int i;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            if ( heRef == null ) {
                continue;
            }
            do {
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
                if ( nextRef == null ) {
                    break;
                }
                addCut(heRef.getStartingVertex().getPosition(),
                    nextRef.getStartingVertex().getPosition(), origin, u, v, cuts);
                heRef = nextRef;
            } while ( heRef != startRef );
        }
    }

    /**
    What `otherFaceRef` leaves on the plane of the face being cut: its edges
    that lie in the plane, and the stretches of the line where the two
    planes meet that are inside `otherFaceRef`.
    */
    /// BORROW: `planeRef`, `otherFaceRef`, `otherPlaneRef`: valid during the call.
    private static void addCutsOfFace(InfinitePlane planeRef, Vector3Dd normal,
        Vector3Dd origin, Vector3Dd u, Vector3Dd v,
        _PolyhedralBoundedSolidFace otherFaceRef, InfinitePlane otherPlaneRef,
        ArrayList<Cut> cuts)
    {
        double eps = numericContext.bigEpsilon();
        ArrayList<Vector3Dd> crossings = new ArrayList<Vector3Dd>();
        int i;
        int j;

        for ( i = 0; i < otherFaceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef =
                otherFaceRef.getBoundariesList().get(i);
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef = startRef;
            if ( heRef == null ) {
                continue;
            }
            do {
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
                if ( nextRef == null ) {
                    break;
                }
                Vector3Dd p = heRef.getStartingVertex().getPosition();
                Vector3Dd q = nextRef.getStartingVertex().getPosition();
                double dp = planeRef.pointDistance(p);
                double dq = planeRef.pointDistance(q);
                boolean pOn = Math.abs(dp) <= eps;
                boolean qOn = Math.abs(dq) <= eps;
                if ( pOn && qOn ) {
                    addCut(p, q, origin, u, v, cuts);
                }
                if ( pOn ) {
                    crossings.add(p);
                }
                else if ( !qOn && (dp < 0.0) != (dq < 0.0) ) {
                    crossings.add(p.add(q.subtract(p).multiply(
                        dp / (dp - dq))));
                }
                heRef = nextRef;
            } while ( heRef != startRef );
        }
        if ( crossings.size() < 2 ) {
            return;
        }
        Vector3Dd direction = normal.crossProduct(otherPlaneRef.getNormal());
        if ( direction.length() <= numericContext.unitVectorTolerance() *
                 otherPlaneRef.getNormal().length() ) {
            // Coplanar faces: the edges in the plane are all there is.
            return;
        }
        // Sort the crossings along the line where the planes meet.
        for ( i = 1; i < crossings.size(); i++ ) {
            Vector3Dd moving = crossings.get(i);
            double key = moving.dotProduct(direction);
            for ( j = i - 1; j >= 0 &&
                  crossings.get(j).dotProduct(direction) > key; j-- ) {
                crossings.set(j + 1, crossings.get(j));
            }
            crossings.set(j + 1, moving);
        }
        for ( i = 0; i + 1 < crossings.size(); i++ ) {
            Vector3Dd p = crossings.get(i);
            Vector3Dd q = crossings.get(i + 1);
            if ( q.subtract(p).length() <= eps ) {
                continue;
            }
            Vector3Dd middle = p.add(q).multiply(0.5);
            if ( otherFaceRef.testPointInside(middle, eps, otherPlaneRef) !=
                 Geometry.OUTSIDE ) {
                addCut(p, q, origin, u, v, cuts);
            }
        }
    }

    private static void addCut(Vector3Dd p, Vector3Dd q, Vector3Dd origin,
        Vector3Dd u, Vector3Dd v, ArrayList<Cut> cuts)
    {
        Vector3Dd a = p.subtract(origin);
        Vector3Dd b = q.subtract(origin);

        cuts.add(new Cut(a.dotProduct(u), a.dotProduct(v), b.dotProduct(u),
            b.dotProduct(v)));
    }

    /**
    Visits every cell the cuts leave on the face, through a point on each
    side of the middle of every piece of every cut.
    */
    /// BORROW: `faceRef`, `planeRef`, `solidRef`, `otherRef`: valid during the call.
    private static boolean someCellIsInside(_PolyhedralBoundedSolidFace faceRef,
        InfinitePlane planeRef, Vector3Dd normal, Vector3Dd origin, Vector3Dd u,
        Vector3Dd v, ArrayList<Cut> cuts, PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidFaceGeometry[] faces,
        PolyhedralBoundedSolid otherRef,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces)
    {
        double eps = numericContext.bigEpsilon();
        double clearance = CLEARANCE_IN_TOLERANCES * eps;
        int i;
        int k;
        int side;

        for ( i = 0; i < cuts.size(); i++ ) {
            Cut cut = cuts.get(i);
            double rx = cut.getEndX() - cut.getStartX();
            double ry = cut.getEndY() - cut.getStartY();
            double length = Math.sqrt(rx * rx + ry * ry);
            if ( length <= eps ) {
                continue;
            }
            double[] stops = stopsAlong(cut, i, cuts, eps);
            for ( k = 0; k + 1 < stops.length; k++ ) {
                if ( (stops[k + 1] - stops[k]) * length <= eps ) {
                    continue;
                }
                double t = (stops[k] + stops[k + 1]) / 2.0;
                for ( side = -1; side <= 1; side += 2 ) {
                    double x = cut.getStartX() + t * rx - side * clearance * ry / length;
                    double y = cut.getStartY() + t * ry + side * clearance * rx / length;
                    Vector3Dd point = origin.add(u.multiply(x))
                        .add(v.multiply(y));
                    if ( faceRef.testPointInside(point, eps, planeRef) !=
                         Geometry.INSIDE ) {
                        continue;
                    }
                    if ( isWitness(point, normal, clearance, solidRef, faces,
                             otherRef, otherFaces) ) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    /**
    `point` is in the interior of a face of `solidRef`, and inside `otherRef` or
    on its boundary. It proves the overlap when a point just off the face,
    at the clearance distance, is inside both solids. Asking for that
    point, and not only for `point` to be inside `otherRef`, keeps the answer
    out of the tolerance band: a face that enters the other solid by one
    tolerance is a contact, not an overlap.
    */
    /// BORROW: `solidRef`, `otherRef`: valid during the call.
    private static boolean isWitness(Vector3Dd point, Vector3Dd normal,
        double clearance, PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidFaceGeometry[] faces,
        PolyhedralBoundedSolid otherRef,
        PolyhedralBoundedSolidFaceGeometry[] otherFaces)
    {
        int status = _PolyhedralBoundedSolidSetNonIntersectingClassifier
            .classifyPointAgainstSolid(otherRef, otherFaces, point);
        int side;

        if ( status == Geometry.OUTSIDE ) {
            return false;
        }
        for ( side = -1; side <= 1; side += 2 ) {
            Vector3Dd under = point.add(normal.multiply(side * clearance));
            if ( _PolyhedralBoundedSolidSetNonIntersectingClassifier
                     .classifyPointAgainstSolid(solidRef, faces, under) ==
                     Geometry.INSIDE &&
                 _PolyhedralBoundedSolidSetNonIntersectingClassifier
                     .classifyPointAgainstSolid(otherRef, otherFaces, under) ==
                     Geometry.INSIDE ) {
                return true;
            }
        }
        return false;
    }

    /**
    Parameters in [0, 1] where `cut` is met by the other cuts, sorted, with
    0 and 1 at the ends: crossings, T-junctions and the ends of the cuts
    that run along it.
    */
    private static double[] stopsAlong(Cut cut, int index,
        ArrayList<Cut> cuts, double eps)
    {
        double rx = cut.getEndX() - cut.getStartX();
        double ry = cut.getEndY() - cut.getStartY();
        double length2 = rx * rx + ry * ry;
        double length = Math.sqrt(length2);
        ArrayList<Double> stops = new ArrayList<Double>();
        int i;
        int j;

        stops.add(Double.valueOf(0.0));
        stops.add(Double.valueOf(1.0));
        for ( i = 0; i < cuts.size(); i++ ) {
            if ( i == index ) {
                continue;
            }
            Cut o = cuts.get(i);
            double wx = o.getEndX() - o.getStartX();
            double wy = o.getEndY() - o.getStartY();
            double otherLength = Math.sqrt(wx * wx + wy * wy);
            double cross = rx * wy - ry * wx;
            // Ends of the other cut that lie on this one.
            addStopAt(o.getStartX(), o.getStartY(), cut, rx, ry, length, length2, eps, stops);
            addStopAt(o.getEndX(), o.getEndY(), cut, rx, ry, length, length2, eps, stops);
            if ( otherLength <= eps || Math.abs(cross) <=
                 numericContext.unitVectorTolerance() * length *
                     otherLength ) {
                continue;
            }
            double qx = o.getStartX() - cut.getStartX();
            double qy = o.getStartY() - cut.getStartY();
            double t = (qx * wy - qy * wx) / cross;
            double s = (qx * ry - qy * rx) / cross;
            if ( t > 0.0 && t < 1.0 && s * otherLength >= -eps &&
                 (s - 1.0) * otherLength <= eps ) {
                stops.add(Double.valueOf(t));
            }
        }
        double[] sorted = new double[stops.size()];
        for ( i = 0; i < sorted.length; i++ ) {
            sorted[i] = stops.get(i).doubleValue();
        }
        for ( i = 1; i < sorted.length; i++ ) {
            double moving = sorted[i];
            for ( j = i - 1; j >= 0 && sorted[j] > moving; j-- ) {
                sorted[j + 1] = sorted[j];
            }
            sorted[j + 1] = moving;
        }
        return sorted;
    }

    private static void addStopAt(double x, double y, Cut cut, double rx,
        double ry, double length, double length2, double eps,
        ArrayList<Double> stops)
    {
        double qx = x - cut.getStartX();
        double qy = y - cut.getStartY();
        double t = (qx * rx + qy * ry) / length2;

        if ( t > 0.0 && t < 1.0 &&
             Math.abs(qx * ry - qy * rx) / length <= eps ) {
            stops.add(Double.valueOf(t));
        }
    }

    /// BORROW: `faceRef`: valid during the call.
    private static Vector3Dd firstVertex(_PolyhedralBoundedSolidFace faceRef)
    {
        if ( faceRef.getBoundariesList().size() < 1 ||
             faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge() == null ) {
            return null;
        }
        return faceRef.getBoundariesList().get(0).getBoundaryStartHalfEdge()
            .getStartingVertex().getPosition();
    }

    private static Vector3Dd unit(Vector3Dd vector)
    {
        double length = vector.length();

        return length > 0.0 ? vector.multiply(1.0 / length) : null;
    }

    /** A unit vector perpendicular to the unit vector `normal`. */
    private static Vector3Dd inPlaneAxis(Vector3Dd normal)
    {
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());
        Vector3Dd helper = ax <= ay && ax <= az ? new Vector3Dd(1, 0, 0) :
            (ay <= az ? new Vector3Dd(0, 1, 0) : new Vector3Dd(0, 0, 1));

        return unit(normal.crossProduct(helper));
    }
}
