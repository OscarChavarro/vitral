//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid;

import java.util.ArrayList;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

/**
Geometric validation helpers for polyhedral B-Reps, centered on the planar
face model of [MANT1988].10.2.1 and the geometric primitives developed in
chapter [MANT1988].13.
*/
public class PolyhedralBoundedSolidGeometricValidator
{
    private PolyhedralBoundedSolidGeometricValidator()
    {
    }

    /**
    Checks whether a set of face vertices can define the planar polygon
    required by [MANT1988].10.2.1 and by the face-equation procedure of
    [MANT1988].13.1.
    */
    public static boolean validateFacePointsAreCoplanar(ArrayList<Vector3Dd> points)
    {
        return validateFacePointsAreCoplanar(points,
            PolyhedralBoundedSolidNumericPolicy.forPoints(points));
    }

    /**
    Implements the coplanarity precondition needed before applying the face
    equation ideas of [MANT1988].13.1 to a polyhedral face from
    [MANT1988].10.2.1.
    */
    public static boolean validateFacePointsAreCoplanar(ArrayList<Vector3Dd> points,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        if ( points == null || points.size() < 3 ) {
            return false;
        }
        if ( numericContext == null ) {
            numericContext = PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }

        Vector3Dd p0;
        Vector3Dd p1;
        Vector3Dd p2;
        p0 = points.get(0);
        boolean foundSeparatedPair = false;

        int i;
        for ( i = 1; i < points.size(); i++ ) {
            p1 = points.get(i);
            if ( PolyhedralBoundedSolidNumericPolicy.pointsSeparated(
                p0, p1, numericContext) ) {
                foundSeparatedPair = true;
                break;
            }
        }
        if ( !foundSeparatedPair ) {
            return false;
        }

        Vector3Dd a;
        Vector3Dd b;
        Vector3Dd n;
        double aDotB;
        /// OWN: used only in this method; released at its end.
        InfinitePlane facePlane = null;
        int j;
        int k;

        // The plane is the one of the last pair (i, j), in ascending
        // order, whose first admissible third point k is not collinear
        // with it. The pairs are visited from the last one backwards and
        // the search stops at the first that gives a plane: the same
        // plane as visiting every pair and keeping the last one, which
        // took a time cubic in the number of points (performance.md).
        for ( i = points.size() - 1; i >= 0 && facePlane == null; i-- ) {
            for ( j = points.size() - 1; j >= 0 && facePlane == null; j-- ) {
                for ( k = 0; k < points.size(); k++ ) {
                    if ( i == j || i == k || j == k ) {
                        continue;
                    }
                    p0 = points.get(i);
                    p1 = points.get(j);
                    p2 = points.get(k);
                    if ( PolyhedralBoundedSolidNumericPolicy.pointsSeparated(
                             p0, p2, numericContext) &&
                         PolyhedralBoundedSolidNumericPolicy.pointsSeparated(
                             p1, p2, numericContext) ) {
                        a = p2.subtract(p0);
                        b = p1.subtract(p0);
                        a = a.normalized();
                        b = b.normalized();
                        aDotB = Math.abs(a.dotProduct(b));
                        if ( aDotB < 1.0 - numericContext.unitVectorTolerance() ) {
                            n = a.crossProduct(b);
                            n = n.normalized();
                            facePlane = new InfinitePlane(n, p0);
                        }
                        break;
                    }
                }
            }
        }

        if ( facePlane == null ) {
            return false;
        }

        for ( i = 1; i < points.size(); i++ ) {
            p0 = points.get(i);
            if ( facePlane.doContainmentTest(p0, numericContext.epsilon()) !=
                 Geometry.LIMIT ) {
                return false;
            }
        }

        return true;
    }

    /// BORROW: `faceRef`: valid during the call.
    public static ArrayList<Vector3Dd> extractPointsFromFace(_PolyhedralBoundedSolidFace faceRef)
    {
        boolean test = true;
        ArrayList<Vector3Dd> points;
        points = new ArrayList<Vector3Dd>();
        int j;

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
                test = false;
                break;
            }
            heStartRef = heRef;
            do {
                heRef = heRef.next();
                if ( heRef == null ) {
                    test = false;
                    break;
                }
                points.add(heRef.getStartingVertex().getPosition());
            } while( heRef != heStartRef );
        }

        if ( !test ) {
            return null;
        }
        return points;
    }

    /**
    Validates that a face instance matches the planar-face assumption from
    [MANT1988].10.2.1.
    */
    /// BORROW: `faceRef`: valid during the call.
    public static boolean validateFaceIsPlanar(_PolyhedralBoundedSolidFace faceRef)
    {
        return validateFaceIsPlanar(faceRef,
            PolyhedralBoundedSolidNumericPolicy.forFace(faceRef));
    }

    /**
    Validates the face-planarity invariant required before evaluating face
    equations as in [MANT1988].13.1.
    */
    /// BORROW: `faceRef`: valid during the call.
    public static boolean validateFaceIsPlanar(_PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        ArrayList<Vector3Dd> points = extractPointsFromFace(faceRef);
        return (points != null) &&
            validateFacePointsAreCoplanar(points, numericContext);
    }

    /**
    Rebuilds the plane equations expected for face nodes in [MANT1988].10.2.1
    by first checking planarity and then evaluating planes in the spirit of
    [MANT1988].13.1.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateAllFacesPlanarityAndPlanes(
        PolyhedralBoundedSolid solidRef, StringBuilder msg)
    {
        return validateAllFacesPlanarityAndPlanes(solidRef,
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef), msg);
    }

    /**
    Applies the face-planarity and face-equation checks corresponding to
    [MANT1988].10.2.1 and [MANT1988].13.1 to every face of the solid.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateAllFacesPlanarityAndPlanes(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        return validateAllFacesPlanarityAndPlanes(solidRef, numericContext, false, msg);
    }

    /**
    As the overload without the flag; with it, a face without area (below
    collapsedFaceAreaThreshold) needs no plane.
    @param acceptingFacesWithoutArea true to let a face whose area is below
    collapsedFaceAreaThreshold go without a plane: the faces of wires and of
    isolated vertices, which go and come back along their edges
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateAllFacesPlanarityAndPlanes(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        boolean acceptingFacesWithoutArea,
        StringBuilder msg)
    {
        int i;
        boolean test = true;
        double areaThreshold = collapsedFaceAreaThreshold(numericContext);
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( acceptingFacesWithoutArea && faceArea(faceRef) < areaThreshold ) {
                continue;
            }
            if ( validateFaceIsPlanar(faceRef, numericContext) ) {
                if ( faceRef.getContainingPlane() == null ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] was not able to compute containing plane\n");
                    test = false;
                }
            }
            else {
                msg.append("  - Face [").append(faceRef.getId()).append("] is not coplanar\n");
                test = false;
            }
        }
        return test;
    }

    /**
    Convenience overload that derives the tolerance context from the solid.
    See {@link #validateConsistentFaceOrientations(PolyhedralBoundedSolid,
    PolyhedralBoundedSolidNumericPolicy.ToleranceContext, StringBuilder)}.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateConsistentFaceOrientations(
        PolyhedralBoundedSolid solidRef, StringBuilder msg)
    {
        return validateConsistentFaceOrientations(solidRef,
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef), msg);
    }

    /**
    Heuristic check for the consistent face-orientation invariant required by
    the 2-manifold boundary model of [MANT1988].10.2.1.  Instead of using a
    global centroid (which produces false positives on hollow shells like
    the Kurlander bowl), this routine compares each face plane normal
    against the normals of its topological neighbours through shared edges.
    An inverted face presents a normal that is strongly anti-parallel to
    every one of its neighbours (cos > 120 degrees, i.e. dot product
    smaller than `-INVERTED_FACE_THRESHOLD`).  Smooth curved surfaces
    (cos < 30 degrees), sharp creases (cos around 0) and even concave
    edges (cos > -0.5) all stay above the threshold; only a flipped
    triangle whose normal opposes every neighbour gets flagged.

    Limitation: still a heuristic.  A face that happens to be isolated
    (no manifold neighbours) is skipped.  False negatives are possible
    when an invariant inversion affects an entire connected patch
    consistently; for the Kurlander bowl case the inverted faces are
    always isolated triangles produced by fan-triangulation, so this is
    not currently an issue.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateConsistentFaceOrientations(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        int i;
        boolean test;

        if ( solidRef == null || solidRef.getPolygonsList() == null ||
             solidRef.getPolygonsList().size() == 0 ) {
            return true;
        }
        if ( numericContext == null ) {
            numericContext =
                PolyhedralBoundedSolidNumericPolicy.defaultContext();
        }
        test = true;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef =
                solidRef.getPolygonsList().get(i);
            if ( !faceAgreesWithNeighbours(faceRef, msg) ) {
                test = false;
            }
        }
        return test;
    }

    private static final double INVERTED_FACE_THRESHOLD = 0.5;

    /// BORROW: `faceRef`: valid during the call.
    private static boolean faceAgreesWithNeighbours(
        _PolyhedralBoundedSolidFace faceRef, StringBuilder msg)
    {
        /// OWN: used only in this method; released at its end.
        InfinitePlane planeF;
        Vector3Dd nF;
        int i;
        int j;
        int neighbourCount;
        int anomalousCount;
        double worstDot;

        if ( faceRef == null || faceRef.getBoundariesList() == null ||
             faceRef.getBoundariesList().size() == 0 ) {
            return true;
        }
        planeF = faceRef.getContainingPlane();
        if ( planeF == null ) {
            return true;
        }
        nF = planeF.getNormal();
        if ( nF == null ) {
            return true;
        }
        neighbourCount = 0;
        anomalousCount = 0;
        worstDot = 1.0;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            if ( loopRef == null || loopRef.getHalfEdgesList() == null ) {
                continue;
            }
            for ( j = 0; j < loopRef.getHalfEdgesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heRef =
                    loopRef.getHalfEdgesList().get(j);
                if ( heRef == null || heRef.mirrorHalfEdge() == null ||
                     heRef.mirrorHalfEdge().getParentLoop() == null ) {
                    continue;
                }
                /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in this
                /// method.
                _PolyhedralBoundedSolidFace neighbourRef =
                    heRef.mirrorHalfEdge().getParentLoop().getParentFace();
                if ( neighbourRef == null || neighbourRef == faceRef ) {
                    continue;
                }
                /// OWN: used only in this method; released at its end.
                InfinitePlane planeN = neighbourRef.getContainingPlane();
                if ( planeN == null ) {
                    continue;
                }
                Vector3Dd nN = planeN.getNormal();
                if ( nN == null ) {
                    continue;
                }
                neighbourCount++;
                double dot = nF.dotProduct(nN);
                if ( dot < worstDot ) {
                    worstDot = dot;
                }
                if ( dot < -INVERTED_FACE_THRESHOLD ) {
                    anomalousCount++;
                }
            }
        }
        // Flag only when EVERY neighbour disagrees strongly (consistent
        // inversion sign).  A single sharp dihedral is not enough.
        if ( neighbourCount >= 2 && anomalousCount == neighbourCount ) {
            if ( msg != null ) {
                msg.append("  - Face [").append(faceRef.getId())
                   .append("] is opposed to all ").append(neighbourCount)
                   .append(" neighbours (worst cos=")
                   .append(String.format("%.3f", worstDot))
                   .append(")\n");
            }
            return false;
        }
        return true;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace faceRef)
    {
        Vector3Dd n = faceRef.getContainingPlane().getNormal();
        if ( Math.abs(n.x()) >= Math.abs(n.y()) && Math.abs(n.x()) >= Math.abs(n.z()) ) {
            return 1;
        }
        if ( Math.abs(n.y()) >= Math.abs(n.x()) && Math.abs(n.y()) >= Math.abs(n.z()) ) {
            return 2;
        }
        return 3;
    }

    private static Vector2Dd projectPointTo2D(Vector3Dd in, int dominantCoordinate)
    {
        if ( dominantCoordinate == 1 ) {
            return new Vector2Dd(in.y(), in.z());
        }
        if ( dominantCoordinate == 2 ) {
            return new Vector2Dd(in.x(), in.z());
        }
        return new Vector2Dd(in.x(), in.y());
    }

    private static double orientation2D(Vector2Dd a, Vector2Dd b, Vector2Dd c)
    {
        return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
    }

    /**
    True when `p` is within the tolerance of the segment. The distance to
    the line is compared, so the answer does not depend on the length of the
    segment.
    */
    private static boolean pointOnSegment2D(Vector2Dd p, Vector2Dd a, Vector2Dd b,
                                            double linearTolerance)
    {
        if ( Math.abs(orientation2D(a, b, p)) >
             linearTolerance * length2D(a, b) ) {
            return false;
        }
        double minX = Math.min(a.x(), b.x()) - linearTolerance;
        double maxX = Math.max(a.x(), b.x()) + linearTolerance;
        double minY = Math.min(a.y(), b.y()) - linearTolerance;
        double maxY = Math.max(a.y(), b.y()) + linearTolerance;
        return p.x() >= minX && p.x() <= maxX && p.y() >= minY && p.y() <= maxY;
    }

    private static double length2D(Vector2Dd a, Vector2Dd b)
    {
        double dx = b.x() - a.x();
        double dy = b.y() - a.y();

        return Math.sqrt(dx * dx + dy * dy);
    }

    private static boolean segmentsIntersect2D(Vector2Dd a1, Vector2Dd a2,
                                               Vector2Dd b1, Vector2Dd b2,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        double linearTolerance =
            PolyhedralBoundedSolidNumericPolicy.linearTolerance2D(numericContext);

        if ( pointsOnBothSides2D(b1, b2, a1, a2, linearTolerance) &&
             pointsOnBothSides2D(a1, a2, b1, b2, linearTolerance) ) {
            return true;
        }

        return pointOnSegment2D(b1, a1, a2, linearTolerance) ||
               pointOnSegment2D(b2, a1, a2, linearTolerance) ||
               pointOnSegment2D(a1, b1, b2, linearTolerance) ||
               pointOnSegment2D(a2, b1, b2, linearTolerance);
    }

    /** True when the line from `a` to `b` separates `p` from `q` clearly. */
    private static boolean pointsOnBothSides2D(Vector2Dd p, Vector2Dd q,
        Vector2Dd a, Vector2Dd b, double linearTolerance)
    {
        double tolerance = linearTolerance * length2D(a, b);
        double sideOfP = orientation2D(a, b, p);
        double sideOfQ = orientation2D(a, b, q);

        return sideOfP > tolerance && sideOfQ < -tolerance ||
               sideOfP < -tolerance && sideOfQ > tolerance;
    }

    /**
    Two edges of one face that meet at a vertex of the solid. A boundary can
    pass more than once through a vertex: two corners of a face that touch
    there, with the surface of the solid going above one side and below the
    other. The edges must have nothing else in common.
    */
    /// BORROW: `heARef`, `heBRef`: valid during the call.
    private static boolean edgesMeetOnlyAtSharedVertex(
        _PolyhedralBoundedSolidHalfEdge heARef,
        _PolyhedralBoundedSolidHalfEdge heBRef, int dominantCoordinate,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex a1Ref = heARef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex a2Ref = heARef.next().getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex b1Ref = heBRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex b2Ref = heBRef.next().getStartingVertex();
        /// BORROW: `a1Ref`, `a2Ref`; valid in this method.
        _PolyhedralBoundedSolidVertex sharedRef;

        if ( a1Ref == b1Ref || a1Ref == b2Ref ) {
            sharedRef = a1Ref;
        }
        else if ( a2Ref == b1Ref || a2Ref == b2Ref ) {
            sharedRef = a2Ref;
        }
        else {
            return false;
        }
        Vector2Dd p = projectPointTo2D(sharedRef.getPosition(), dominantCoordinate);
        Vector2Dd a = projectPointTo2D(
            (sharedRef == a1Ref ? a2Ref : a1Ref).getPosition(), dominantCoordinate);
        Vector2Dd b = projectPointTo2D(
            (sharedRef == b1Ref ? b2Ref : b1Ref).getPosition(), dominantCoordinate);
        double linearTolerance =
            PolyhedralBoundedSolidNumericPolicy.linearTolerance2D(numericContext);

        return !pointOnSegment2D(a, p, b, linearTolerance) &&
               !pointOnSegment2D(b, p, a, linearTolerance);
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call.
    private static boolean loopHasSelfIntersection(_PolyhedralBoundedSolidFace faceRef,
                                                   _PolyhedralBoundedSolidLoop loopRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
                                                   StringBuilder msg)
    {
        int n = loopRef.getHalfEdgesList().size();
        if ( n < 3 ) {
            msg.append("  - Face [").append(faceRef.getId())
               .append("] has a loop with fewer than 3 edges.\n");
            return true;
        }

        int dominantCoordinate = dominantCoordinateForFace(faceRef);
        int i;
        int j;
        for ( i = 0; i < n; i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heARef = loopRef.getHalfEdgesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heANextRef = heARef.next();
            if ( heANextRef == null ) {
                msg.append("  - Face [").append(faceRef.getId())
                   .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            Vector2Dd a1 = projectPointTo2D(heARef.getStartingVertex().getPosition(), dominantCoordinate);
            Vector2Dd a2 = projectPointTo2D(heANextRef.getStartingVertex().getPosition(), dominantCoordinate);

            for ( j = i+1; j < n; j++ ) {
                if ( j == (i+1)%n || i == (j+1)%n ) {
                    continue;
                }
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heBRef = loopRef.getHalfEdgesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heBNextRef = heBRef.next();
                if ( heBNextRef == null ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                Vector2Dd b1 = projectPointTo2D(heBRef.getStartingVertex().getPosition(), dominantCoordinate);
                Vector2Dd b2 = projectPointTo2D(heBNextRef.getStartingVertex().getPosition(), dominantCoordinate);

                if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                     !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                         dominantCoordinate, numericContext) ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] has a self-intersecting loop.\n");
                    return true;
                }
            }
        }
        return false;
    }

    /// BORROW: `faceRef`, `loopARef`, `loopBRef`: valid during the call.
    private static boolean loopsIntersect(_PolyhedralBoundedSolidFace faceRef,
                                          _PolyhedralBoundedSolidLoop loopARef,
                                          _PolyhedralBoundedSolidLoop loopBRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
                                          StringBuilder msg)
    {
        int dominantCoordinate = dominantCoordinateForFace(faceRef);
        int i;
        int j;
        for ( i = 0; i < loopARef.getHalfEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heARef = loopARef.getHalfEdgesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heANextRef = heARef.next();
            if ( heANextRef == null ) {
                msg.append("  - Face [").append(faceRef.getId())
                   .append("] has a non-closed loop during strict validation.\n");
                return true;
            }
            Vector2Dd a1 = projectPointTo2D(heARef.getStartingVertex().getPosition(), dominantCoordinate);
            Vector2Dd a2 = projectPointTo2D(heANextRef.getStartingVertex().getPosition(), dominantCoordinate);

            for ( j = 0; j < loopBRef.getHalfEdgesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heBRef = loopBRef.getHalfEdgesList().get(j);
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge heBNextRef = heBRef.next();
                if ( heBNextRef == null ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] has a non-closed loop during strict validation.\n");
                    return true;
                }
                Vector2Dd b1 = projectPointTo2D(heBRef.getStartingVertex().getPosition(), dominantCoordinate);
                Vector2Dd b2 = projectPointTo2D(heBNextRef.getStartingVertex().getPosition(), dominantCoordinate);
                if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                     !edgesMeetOnlyAtSharedVertex(heARef, heBRef,
                         dominantCoordinate, numericContext) ) {
                    msg.append("  - Face [").append(faceRef.getId())
                       .append("] has intersecting loops.\n");
                    return true;
                }
            }
        }
        return false;
    }

    /**
    Tolerances to look for elements that touch or cross each other: a tenth
    of the usual ones. The set operations can leave details as small as the
    usual ones, which must not be taken for contacts.
    */
    private static PolyhedralBoundedSolidNumericPolicy.ToleranceContext
    contactContext(
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        return PolyhedralBoundedSolidNumericPolicy.fromScale(
            0.1 * numericContext.modelScale());
    }

    /**
    Validates that loops can act as proper planar face boundaries, consistent
    with the face/loop organization of [MANT1988].10.2.1 and the planar
    geometric reasoning of chapter [MANT1988].13.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateLoopsStrict(PolyhedralBoundedSolid solidRef, StringBuilder msg)
    {
        return validateLoopsStrict(solidRef,
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef), msg);
    }

    /**
    Enforces strict geometric loop consistency for the planar polygons assumed
    by [MANT1988].10.2.1 and manipulated by the geometric tools of chapter
    [MANT1988].13.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateLoopsStrict(PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext contact =
            contactContext(numericContext);
        int i;
        int j;
        int k;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            if ( faceRef.getContainingPlane() == null ) {
                msg.append("  - Face [").append(faceRef.getId())
                   .append("] has no containing plane for strict checks.\n");
                return false;
            }

            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(j);
                if ( loopHasSelfIntersection(faceRef, loopRef, contact, msg) ) {
                    return false;
                }
            }
            for ( j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                for ( k = j+1; k < faceRef.getBoundariesList().size(); k++ ) {
                    if ( loopsIntersect(faceRef, faceRef.getBoundariesList().get(j),
                                        faceRef.getBoundariesList().get(k),
                                        contact, msg) ) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    /**
    True when all the vertices of one of the faces are within the tolerance
    of the plane of the other. An angle would not do: two big faces can make
    a small one and be far apart away from their common edge.
    */
    /// BORROW: `faceARef`, `faceBRef`, `planeARef`, `planeBRef`: valid during the call.
    private static boolean facesAreCoplanar(_PolyhedralBoundedSolidFace faceARef,
                                            _PolyhedralBoundedSolidFace faceBRef,
        InfinitePlane planeARef, InfinitePlane planeBRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        return planeARef != null && planeBRef != null &&
            (faceIsOnPlane(faceARef, planeBRef, numericContext) ||
             faceIsOnPlane(faceBRef, planeARef, numericContext));
    }

    /** True when all the vertices of the face are within the tolerance. */
    /// BORROW: `faceRef`, `planeRef`: valid during the call.
    private static boolean faceIsOnPlane(_PolyhedralBoundedSolidFace faceRef,
        InfinitePlane planeRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;
        int j;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            for ( j = 0; j < loopRef.getHalfEdgesList().size(); j++ ) {
                if ( Math.abs(planeRef.pointDistance(
                         loopRef.getHalfEdgesList().get(j).getStartingVertex().getPosition())) >
                     numericContext.bigEpsilon() ) {
                    return false;
                }
            }
        }
        return true;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    private static boolean segmentSharesEndpoint(_PolyhedralBoundedSolidHalfEdge aRef,
                                                 _PolyhedralBoundedSolidHalfEdge bRef)
    {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge anRef = aRef.next();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge bnRef = bRef.next();
        if ( anRef == null || bnRef == null ) {
            return false;
        }
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex a0Ref = aRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex a1Ref = anRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex b0Ref = bRef.getStartingVertex();
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this
        /// method.
        _PolyhedralBoundedSolidVertex b1Ref = bnRef.getStartingVertex();
        return a0Ref == b0Ref || a0Ref == b1Ref || a1Ref == b0Ref || a1Ref == b1Ref;
    }

    /// BORROW: `vRef`, `faceRef`, `faceGeometryRef`: valid during the call.
    private static boolean vertexStrictlyInsideFace(_PolyhedralBoundedSolidVertex vRef,
                                                    _PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidFaceGeometry faceGeometryRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this method.
        InfinitePlane planeRef = faceGeometryRef.getPlane();
        if ( planeRef.doContainmentTest(vRef.getPosition(),
            numericContext.bigEpsilon()) != Geometry.LIMIT ) {
            return false;
        }
        if ( faceGeometryRef.projectionExcludes(vRef.getPosition(),
                 numericContext.bigEpsilon()) ) {
            return false;
        }
        return faceRef.testPointInside(vRef.getPosition(), numericContext.bigEpsilon(),
            planeRef) == Geometry.INSIDE;
    }

    /// BORROW: `heRef`, `faceRef`, `faceGeometryRef`: valid during the call.
    private static boolean edgePiercesFaceInterior(_PolyhedralBoundedSolidHalfEdge heRef,
                                                   _PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidFaceGeometry faceGeometryRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this method.
        InfinitePlane planeRef = faceGeometryRef.getPlane();
        if ( nextRef == null || planeRef == null ) {
            return false;
        }

        Vector3Dd p0 = heRef.getStartingVertex().getPosition();
        Vector3Dd p1 = nextRef.getStartingVertex().getPosition();
        double d0 = planeRef.pointDistance(p0);
        double d1 = planeRef.pointDistance(p1);

        if ( Math.abs(d0) <= numericContext.bigEpsilon() &&
             Math.abs(d1) <= numericContext.bigEpsilon() ) {
            return false;
        }
        if ( d0*d1 > 0 ) {
            return false;
        }

        double denom = d0 - d1;
        if ( PolyhedralBoundedSolidNumericPolicy.isZero(denom, numericContext) ) {
            return false;
        }
        double t = d0 / denom;
        if ( !PolyhedralBoundedSolidNumericPolicy
            .unitIntervalContainsStrictly(t, numericContext) ) {
            return false;
        }

        Vector3Dd p = p0.add(p1.subtract(p0).multiply(t));
        if ( faceGeometryRef.projectionExcludes(p, numericContext.bigEpsilon()) ) {
            return false;
        }
        return faceRef.testPointInside(p, numericContext.bigEpsilon(), planeRef) ==
            Geometry.INSIDE;
    }

    /// BORROW: `faceARef`, `faceBRef`, `geometryARef`, `geometryBRef`: valid during the call.
    private static boolean facesHaveImproperIntersection(_PolyhedralBoundedSolidFace faceARef,
                                                         _PolyhedralBoundedSolidFace faceBRef,
        PolyhedralBoundedSolidFaceGeometry geometryARef,
        PolyhedralBoundedSolidFaceGeometry geometryBRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
                                                         StringBuilder msg)
    {
        int i;
        int j;
        int k;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidHalfEdge heRef;

        for ( i = 0; i < faceARef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceARef.getBoundariesList().get(i);
            for ( j = 0; j < loopRef.getHalfEdgesList().size(); j++ ) {
                heRef = loopRef.getHalfEdgesList().get(j);
                if ( geometryBRef.getPlane() != null &&
                     vertexStrictlyInsideFace(heRef.getStartingVertex(), faceBRef,
                                              geometryBRef, numericContext) ) {
                    msg.append("  - Faces [").append(faceARef.getId()).append("] and [")
                       .append(faceBRef.getId()).append("] intersect improperly.\n");
                    return true;
                }
                if ( edgePiercesFaceInterior(heRef, faceBRef, geometryBRef,
                                             numericContext) ) {
                    msg.append("  - Faces [").append(faceARef.getId()).append("] and [")
                       .append(faceBRef.getId()).append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        for ( i = 0; i < faceBRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceBRef.getBoundariesList().get(i);
            for ( j = 0; j < loopRef.getHalfEdgesList().size(); j++ ) {
                heRef = loopRef.getHalfEdgesList().get(j);
                if ( geometryARef.getPlane() != null &&
                     vertexStrictlyInsideFace(heRef.getStartingVertex(), faceARef,
                                              geometryARef, numericContext) ) {
                    msg.append("  - Faces [").append(faceARef.getId()).append("] and [")
                       .append(faceBRef.getId()).append("] intersect improperly.\n");
                    return true;
                }
                if ( edgePiercesFaceInterior(heRef, faceARef, geometryARef,
                                             numericContext) ) {
                    msg.append("  - Faces [").append(faceARef.getId()).append("] and [")
                       .append(faceBRef.getId()).append("] intersect improperly.\n");
                    return true;
                }
            }
        }

        if ( facesAreCoplanar(faceARef, faceBRef, geometryARef.getPlane(),
                 geometryBRef.getPlane(), numericContext) ) {
            int dominantCoordinate = dominantCoordinateForFace(faceARef);
            for ( i = 0; i < faceARef.getBoundariesList().size(); i++ ) {
                /// BORROW: result of `CircularArrayList.get`; valid in this method.
                _PolyhedralBoundedSolidLoop loopARef = faceARef.getBoundariesList().get(i);
                for ( j = 0; j < loopARef.getHalfEdgesList().size(); j++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidHalfEdge heARef = loopARef.getHalfEdgesList().get(j);
                    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
                    /// method.
                    _PolyhedralBoundedSolidHalfEdge heANextRef = heARef.next();
                    if ( heANextRef == null ) {
                        continue;
                    }
                    Vector2Dd a1 = projectPointTo2D(heARef.getStartingVertex().getPosition(), dominantCoordinate);
                    Vector2Dd a2 = projectPointTo2D(heANextRef.getStartingVertex().getPosition(), dominantCoordinate);

                    for ( k = 0; k < faceBRef.getBoundariesList().size(); k++ ) {
                        /// BORROW: result of `CircularArrayList.get`; valid in this method.
                        _PolyhedralBoundedSolidLoop loopBRef = faceBRef.getBoundariesList().get(k);
                        for ( int m = 0; m < loopBRef.getHalfEdgesList().size(); m++ ) {
                            /// BORROW: result of `CircularArrayList.get`; valid in this method.
                            _PolyhedralBoundedSolidHalfEdge heBRef = loopBRef.getHalfEdgesList().get(m);
                            /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in
                            /// this method.
                            _PolyhedralBoundedSolidHalfEdge heBNextRef = heBRef.next();
                            if ( heBNextRef == null ) {
                                continue;
                            }
                            if ( heARef.getParentEdge() == heBRef.getParentEdge() ) {
                                continue;
                            }
                            Vector2Dd b1 = projectPointTo2D(heBRef.getStartingVertex().getPosition(), dominantCoordinate);
                            Vector2Dd b2 = projectPointTo2D(heBNextRef.getStartingVertex().getPosition(), dominantCoordinate);
                            if ( segmentsIntersect2D(a1, a2, b1, b2, numericContext) &&
                                 !segmentSharesEndpoint(heARef, heBRef) ) {
                                msg.append("  - Faces [").append(faceARef.getId()).append("] and [")
                                   .append(faceBRef.getId()).append("] intersect improperly.\n");
                                return true;
                            }
                        }
                    }
                }
            }
        }

        return false;
    }

    /**
    Validates the no-self-intersection requirement stated for valid boundary
    models in [MANT1988].15.2, criterion 3.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateFaceIntersectionsStrict(
        PolyhedralBoundedSolid solidRef, StringBuilder msg)
    {
        return validateFaceIntersectionsStrict(solidRef,
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef), msg);
    }

    /**
    Applies strict face/face intersection checks to preserve the validity
    condition from [MANT1988].15.2, criterion 3, using predicates from chapter
    [MANT1988].13.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateFaceIntersectionsStrict(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext contact =
            contactContext(numericContext);
        int i;
        int j;
        int n = solidRef.getPolygonsList().size();
        _PolyhedralBoundedSolidFace[] faces = new _PolyhedralBoundedSolidFace[n];
        PolyhedralBoundedSolidFaceGeometry[] geometry;
        double[] margin = new double[n];

        // Stage G (Fable5.2Analysis.md): planes are computed once per pass
        // instead of once per face pair and per point, and face pairs whose
        // grown boxes are apart are skipped. Every improper intersection has
        // a witness point that lies in both grown boxes: a vertex of one face
        // inside the other, the point where an edge pierces a face, or a
        // crossing of two coplanar edges.
        geometry = PolyhedralBoundedSolidFaceGeometry.of(solidRef);
        for ( i = 0; i < n; i++ ) {
            faces[i] = solidRef.getPolygonsList().get(i);
            margin[i] = geometry[i].containmentMargin(
                contact.bigEpsilon());
        }
        for ( i = 0; i < n; i++ ) {
            for ( j = i+1; j < n; j++ ) {
                if ( geometry[i].boxSeparatedFrom(geometry[j],
                         margin[i] + margin[j]) ) {
                    continue;
                }
                if ( facesHaveImproperIntersection(faces[i], faces[j],
                         geometry[i], geometry[j], contact, msg) ) {
                    return false;
                }
            }
        }
        return true;
    }

    /**
    Area below which a face is collapsed: VSDK.EPSILON scaled by the square
    of the model scale, so that it equals EPSILON for models of unit size and
    is invariant under a uniform change of units.
    */
    public static double collapsedFaceAreaThreshold(
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        return VSDK.EPSILON * numericContext.modelScale() *
            numericContext.modelScale();
    }

    /**
    Area of a face: half the length of the Newell vector summed over all its
    loops, so inner loops (holes, oriented the other way) are subtracted.
    */
    /// BORROW: `faceRef`: valid during the call.
    public static double faceArea(_PolyhedralBoundedSolidFace faceRef)
    {
        double nx = 0.0;
        double ny = 0.0;
        double nz = 0.0;
        int i;

        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in
            /// this method.
            _PolyhedralBoundedSolidHalfEdge startRef;
            /// BORROW: `startRef`, `nextRef`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge heRef;
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge();
            heRef = startRef;
            do {
                /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this method.
                _PolyhedralBoundedSolidHalfEdge nextRef = heRef.next();
                if ( nextRef == null ) {
                    break;
                }
                Vector3Dd p = heRef.getStartingVertex().getPosition();
                Vector3Dd q = nextRef.getStartingVertex().getPosition();
                nx += (p.y() - q.y()) * (p.z() + q.z());
                ny += (p.z() - q.z()) * (p.x() + q.x());
                nz += (p.x() - q.x()) * (p.y() + q.y());
                heRef = nextRef;
            } while ( heRef != startRef );
        }
        return 0.5 * Math.sqrt(nx * nx + ny * ny + nz * nz);
    }

    /**
    Rejects collapsed laminae. A lamina is a shell made of exactly two faces
    (which then share all their edges, back to back); it has zero volume and
    is a valid result. It is collapsed when its area is below
    collapsedFaceAreaThreshold. Small faces of shells that enclose volume
    (slivers of a tessellation) are not judged by this rule.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateNoCollapsedLaminae(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        StringBuilder msg)
    {
        double threshold = collapsedFaceAreaThreshold(numericContext);
        java.util.IdentityHashMap<_PolyhedralBoundedSolidFace, Integer> shellOf =
            new java.util.IdentityHashMap<>();
        java.util.ArrayList<java.util.ArrayList<_PolyhedralBoundedSolidFace>>
            shells = new java.util.ArrayList<>();
        boolean ok = true;
        int i;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace seedRef = solidRef.getPolygonsList().get(i);
            if ( shellOf.containsKey(seedRef) ) {
                continue;
            }
            java.util.ArrayList<_PolyhedralBoundedSolidFace> shell =
                new java.util.ArrayList<>();
            java.util.ArrayDeque<_PolyhedralBoundedSolidFace> pending =
                new java.util.ArrayDeque<>();
            shellOf.put(seedRef, shells.size());
            pending.add(seedRef);
            while ( !pending.isEmpty() ) {
                /// BORROW: result of `ArrayDeque.pollFirst`; valid in this method.
                _PolyhedralBoundedSolidFace faceRef = pending.poll();
                shell.add(faceRef);
                for ( int j = 0; j < faceRef.getBoundariesList().size(); j++ ) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this method.
                    _PolyhedralBoundedSolidLoop loopRef =
                        faceRef.getBoundariesList().get(j);
                    for ( int k = 0; k < loopRef.getHalfEdgesList().size(); k++ ) {
                        /// BORROW: result of `CircularArrayList.get`; valid in this method.
                        _PolyhedralBoundedSolidHalfEdge heRef =
                            loopRef.getHalfEdgesList().get(k);
                        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge.mirrorHalfEdge`;
                        /// valid in this method.
                        _PolyhedralBoundedSolidHalfEdge mateRef =
                            heRef.getParentEdge() == null ? null :
                            heRef.mirrorHalfEdge();
                        if ( mateRef == null || mateRef.getParentLoop() == null ) {
                            continue;
                        }
                        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getParentFace`; valid in
                        /// this method.
                        _PolyhedralBoundedSolidFace otherRef =
                            mateRef.getParentLoop().getParentFace();
                        if ( otherRef != null && !shellOf.containsKey(otherRef) ) {
                            shellOf.put(otherRef, shells.size());
                            pending.add(otherRef);
                        }
                    }
                }
            }
            shells.add(shell);
        }

        for ( i = 0; i < shells.size(); i++ ) {
            java.util.ArrayList<_PolyhedralBoundedSolidFace> shell =
                shells.get(i);
            if ( shell.size() != 2 ) {
                continue;
            }
            double area = faceArea(shell.get(0));
            if ( area < threshold ) {
                msg.append("  - Lamina of faces [").append(shell.get(0).getId())
                   .append("] and [").append(shell.get(1).getId())
                   .append("] is collapsed: area ").append(area)
                   .append(" < ").append(threshold).append(".\n");
                ok = false;
            }
        }
        return ok;
    }

    /**
    Checks that no two distinct vertices in {@code solidRef} are geometrically
    coincident (distance ≤ {@code context.bigEpsilon()}).  Coincident vertices
    in a boolean operand can cause the null-edge connector of [MANT1988].15.7
    to produce "loose" half-edges and an empty result.
    @param solidRef solid to inspect.
    @param context tolerance context; use {@code forSolids(a,b)} for boolean
    operand pairs so both solids share the same scale.
    @param msg collects one line per coincident pair found.
    @return true when no coincident vertices are found.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateNoCoincidentVertices(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext context,
        StringBuilder msg)
    {
        int i;
        int j;
        boolean ok;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidVertex viRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidVertex vjRef;

        ok = true;
        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            viRef = solidRef.getVerticesList().get(i);
            if ( viRef == null || viRef.getPosition() == null ) {
                continue;
            }
            for ( j = i + 1; j < solidRef.getVerticesList().size(); j++ ) {
                vjRef = solidRef.getVerticesList().get(j);
                if ( vjRef == null || vjRef.getPosition() == null ) {
                    continue;
                }
                if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                         viRef.getPosition(), vjRef.getPosition(), context) ) {
                    msg.append("  coincident vertices: v").append(viRef.getId())
                       .append(" and v").append(vjRef.getId())
                       .append(" at ").append(viRef.getPosition()).append("\n");
                    ok = false;
                }
            }
        }
        return ok;
    }

    /**
    Checks that {@code solidRef.getMaxFaceId()} and {@code solidRef.getMaxVertexId()}
    are consistent with the IDs actually present in the face and vertex lists.
    Specifically: no face id exceeds maxFaceId, no vertex id exceeds maxVertexId,
    and no two faces (or vertices) share the same id.
    @param solidRef solid to inspect.
    @param msg collects one line per violation found.
    @return true when IDs are unique and the stored maxima cover all elements.
    */
    /// BORROW: `solidRef`: valid during the call.
    public static boolean validateUniqueFaceAndVertexIds(
        PolyhedralBoundedSolid solidRef,
        StringBuilder msg)
    {
        boolean ok;
        int i;
        int j;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace fiRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidFace fjRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidVertex viRef;
        /// BORROW: result of `CircularArrayList.get`; valid in this method.
        _PolyhedralBoundedSolidVertex vjRef;

        ok = true;

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            fiRef = solidRef.getPolygonsList().get(i);
            if ( fiRef == null ) {
                continue;
            }
            if ( fiRef.getId() > solidRef.getMaxFaceId() ) {
                msg.append("  face id ").append(fiRef.getId())
                   .append(" exceeds maxFaceId=").append(solidRef.getMaxFaceId())
                   .append("\n");
                ok = false;
            }
            for ( j = i + 1; j < solidRef.getPolygonsList().size(); j++ ) {
                fjRef = solidRef.getPolygonsList().get(j);
                if ( fjRef != null && fiRef.getId() == fjRef.getId() ) {
                    msg.append("  duplicate face id=").append(fiRef.getId()).append("\n");
                    ok = false;
                }
            }
        }

        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            viRef = solidRef.getVerticesList().get(i);
            if ( viRef == null ) {
                continue;
            }
            if ( viRef.getId() > solidRef.getMaxVertexId() ) {
                msg.append("  vertex id ").append(viRef.getId())
                   .append(" exceeds maxVertexId=").append(solidRef.getMaxVertexId())
                   .append("\n");
                ok = false;
            }
            for ( j = i + 1; j < solidRef.getVerticesList().size(); j++ ) {
                vjRef = solidRef.getVerticesList().get(j);
                if ( vjRef != null && viRef.getId() == vjRef.getId() ) {
                    msg.append("  duplicate vertex id=").append(viRef.getId()).append("\n");
                    ok = false;
                }
            }
        }

        return ok;
    }
}
