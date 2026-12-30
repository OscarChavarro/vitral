//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidEulerOperators;

import java.util.ArrayList;
import java.util.Collections;

import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidFaceGeometry;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidGeometricValidator;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

/**
Containment of points and shells, and contacts of area, for the set
operations: what decides a part of a solid that no intersection curve
crosses ([MANT1988] Sec. 15.4).
*/
final class _PolyhedralBoundedSolidSetNonIntersectingClassifier
    extends _PolyhedralBoundedSolidOperator
{
    private _PolyhedralBoundedSolidSetNonIntersectingClassifier()
    {
    }

    /**
    Lamina policy for the intersection of solids that share part of a face
    and nothing else (STACKED_BLOCKS): the shared part is returned as
    laminae, zero volume, valid and easy to display, not as the regularised
    empty set. A contact whose area is below the collapsed face threshold
    gives no lamina: a collapsed lamina is not a valid result (see
    _GeometricCollapsedLaminaStrategy).

    <p>The laminae are an addition to the regularised answer, so they are
    given only when they are a valid solid. `outResRef` stays empty when a
    shared part is not the intersection of two convex faces, or when two
    laminae touch each other.</p>

    <p>This is part of the "no intersections found" resolution of the
    pipeline ([MANT1988] 15.4).</p>
    */
    /// BORROW: `inSolidARef`, `inSolidBRef`, `outResRef`: valid during the call.
    static void appendContactLaminae(PolyhedralBoundedSolid inSolidARef,
        PolyhedralBoundedSolid inSolidBRef, PolyhedralBoundedSolid outResRef)
    {
        /// OWN: used only in this method; released at its end.
        PolyhedralBoundedSolid laminae = new PolyhedralBoundedSolid();
        int i;
        int j;

        for ( i = 0; i < inSolidARef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceARef =
                inSolidARef.getPolygonsList().get(i);
            for ( j = 0; j < inSolidBRef.getPolygonsList().size(); j++ ) {
                /// ARENA: face of the solid's `polygonsList`; released with the solid.
                _PolyhedralBoundedSolidFace faceBRef =
                    inSolidBRef.getPolygonsList().get(j);
                if ( !coplanarFaces(faceARef, faceBRef) ||
                     !partialCoplanarFaceAreaOverlap(faceARef, faceBRef) ) {
                    continue;
                }
                if ( !isConvex(faceARef) || !isConvex(faceBRef) ) {
                    return;
                }
                ArrayList<Vector3Dd> polygon =
                    coplanarFaceIntersectionPolygon(faceARef, faceBRef);
                if ( polygonArea(polygon) >=
                     PolyhedralBoundedSolidGeometricValidator
                         .collapsedFaceAreaThreshold(numericContext) ) {
                    laminae.merge(createLaminaFromPolygon(polygon));
                }
            }
        }
        if ( laminae.getPolygonsList().size() > 0 &&
             _PolyhedralBoundedSolidSetOperator.findNonManifoldContact(
                 laminae) == null &&
             PolyhedralBoundedSolidGeometricValidator
                 .validateFaceIntersectionsStrict(laminae,
                     new StringBuilder()) ) {
            outResRef.merge(laminae);
        }
    }

    /** True for a face with one loop that turns only to the left. */
    /// BORROW: `faceRef`: valid during the call.
    private static boolean isConvex(_PolyhedralBoundedSolidFace faceRef)
    {
        /// ARENA: loop of the `boundariesList` of its face; released with the solid.
        _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(0);
        Vector3Dd normal = faceRef.getContainingPlane().getNormal();
        int i;

        if ( faceRef.getBoundariesList().size() != 1 ) {
            return false;
        }
        for ( i = 0; i < loopRef.getHalfEdgesList().size(); i++ ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef = loopRef.getHalfEdgesList().get(i);
            Vector3Dd p = heRef.getStartingVertex().getPosition();
            Vector3Dd previous = heRef.previous().getStartingVertex().getPosition();
            Vector3Dd next = heRef.next().getStartingVertex().getPosition();
            Vector3Dd in = p.subtract(previous);
            if ( in.crossProduct(next.subtract(p)).dotProduct(normal) <
                 -numericContext.bigEpsilon() * in.length() ) {
                return false;
            }
        }
        return true;
    }

    /**
    Precomputes the containing plane and the bounding box of every face of
    {@code solidRef}, indexed by face position. Point classification tests many
    points against the same unmutated solid, so computing each plane once
    (instead of once per point per face) removes the dominant
    Newell/tolerance-context recompute from the hot path, and the box skips
    the point-in-face test for points far from the face (Stage G). The
    returned array is only valid while {@code solidRef} is not mutated.
    */
    /// BORROW: `solidRef`: valid during the call.
    private static PolyhedralBoundedSolidFaceGeometry[] precomputeFacePlanes(
        PolyhedralBoundedSolid solidRef)
    {
        if ( solidRef == null ) {
            return new PolyhedralBoundedSolidFaceGeometry[0];
        }
        return PolyhedralBoundedSolidFaceGeometry.of(solidRef);
    }

    /// BORROW: `solidRef`: valid during the call.
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidFaceGeometry[] facePlanes,
        Vector3Dd point)
    {
        return classifyPointAgainstSolid(solidRef, facePlanes, point,
            numericContext.bigEpsilon());
    }

    /**
    @param surfaceTolerance distance to the surface of the solid up to which
           the answer is LIMIT
    */
    /// BORROW: `solidRef`: valid during the call.
    static int classifyPointAgainstSolid(PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidFaceGeometry[] facePlanes,
        Vector3Dd point, double surfaceTolerance)
    {
        int i;
        int j;
        /// ARENA: face of the solid's `polygonsList`; released with the solid.
        _PolyhedralBoundedSolidFace faceRef;
        double eps = numericContext.bigEpsilon();
        int insideVotes = 0;
        int outsideVotes = 0;

        if ( solidRef == null || solidRef.getPolygonsList().size() < 1 ) {
            return Geometry.OUTSIDE;
        }

        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            faceRef = solidRef.getPolygonsList().get(i);
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this
            /// method.
            InfinitePlane facePlaneRef = facePlanes[i].getPlane();
            if ( facePlaneRef == null ) {
                continue;
            }
            if ( Math.abs(facePlaneRef.pointDistance(point)) <=
                     surfaceTolerance &&
                 !facePlanes[i].projectionExcludes(point, surfaceTolerance) &&
                 faceRef.testPointInside(point, surfaceTolerance, facePlaneRef) !=
                     Geometry.OUTSIDE ) {
                return Geometry.LIMIT;
            }
        }

        Vector3Dd[] dirs = {
            new Vector3Dd(1.0, 0.371, 0.137),
            new Vector3Dd(0.193, 1.0, 0.417),
            new Vector3Dd(0.217, 0.173, 1.0)
        };

        for ( j = 0; j < dirs.length; j++ ) {
            int hits = 0;
            boolean ambiguous = false;
            ArrayList<Double> distances = new ArrayList<Double>();
            Ray ray = new Ray(point, dirs[j]);

            for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
                faceRef = solidRef.getPolygonsList().get(i);
                /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry.getPlane`; valid in this
                /// method.
                InfinitePlane facePlaneRef = facePlanes[i].getPlane();
                if ( facePlaneRef == null ) {
                    ambiguous = true;
                    break;
                }
                Ray rayHit = new Ray(ray);
                Ray hit = facePlaneRef.doIntersectionFirstHit(rayHit);
                if ( hit == null ) {
                    continue;
                }
                if ( hit.getT() <= eps ) {
                    continue;
                }

                Vector3Dd pi = hit.getOrigin().add(
                    hit.getDirection().multiply(hit.getT()));
                if ( facePlanes[i].projectionExcludes(pi, eps) ) {
                    continue;
                }
                int status = faceRef.testPointInside(pi, eps, facePlaneRef);
                if ( status == Geometry.LIMIT ) {
                    ambiguous = true;
                    break;
                }
                if ( status == Geometry.INSIDE ) {
                    boolean duplicated = false;
                    int k;
                    for ( k = 0; k < distances.size(); k++ ) {
                        if ( Math.abs(distances.get(k).doubleValue() - hit.getT())
                             <= eps ) {
                            duplicated = true;
                            break;
                        }
                    }
                    if ( !duplicated ) {
                        distances.add(Double.valueOf(hit.getT()));
                        hits++;
                    }
                }
            }

            if ( !ambiguous ) {
                if ( (hits % 2) == 1 ) {
                    insideVotes++;
                }
                else {
                    outsideVotes++;
                }
            }
        }

        if ( insideVotes > outsideVotes ) {
            return Geometry.INSIDE;
        }
        if ( outsideVotes > insideVotes ) {
            return Geometry.OUTSIDE;
        }
        return Geometry.LIMIT;
    }

    /**
    Witness test used to tell a right empty result from a lost solid
    (Fable5.2Analysis.md Stage F step 4): true when some point is interior
    to both solids, so their intersection cannot be empty. The operands
    must be intact (not consumed by a set operation).
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    static boolean interiorsOverlap(PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef)
    {
        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidARef, solidBRef));
        return hasConfirmedInteriorOverlap(solidARef, solidBRef);
    }

    /**
    Witness test for A \ B: true when a vertex or a face interior witness
    of `solidARef` lies strictly outside `solidBRef`. A boundary point of A
    outside B has interior points of A around it that are outside B, so
    A \ B cannot be empty. (The converse does not hold, so a false answer
    proves nothing.)
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    static boolean hasBoundaryPointOutside(PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef)
    {
        PolyhedralBoundedSolidFaceGeometry[] planesB;
        int i;

        setNumericContext(
            PolyhedralBoundedSolidNumericPolicy.forSolids(solidARef, solidBRef));
        planesB = precomputeFacePlanes(solidBRef);
        for ( i = 0; i < solidARef.getVerticesList().size(); i++ ) {
            if ( classifyPointAgainstSolid(solidBRef, planesB,
                     solidARef.getVerticesList().get(i).getPosition()) ==
                 Geometry.OUTSIDE ) {
                return true;
            }
        }
        return someFaceWitnessIsOutside(solidARef, solidBRef, planesB);
    }

    /**
    True when some point is strictly inside both solids. Decided from the
    boundaries by {@link _PolyhedralBoundedSolidInteriorOverlap}, without
    sampling.
    */
    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    private static boolean hasConfirmedInteriorOverlap(
        PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef)
    {
        return _PolyhedralBoundedSolidInteriorOverlap.interiorsOverlap(
            solidARef, solidBRef);
    }

    /// BORROW: `solidARef`, `solidBRef`: valid during the call.
    private static boolean someFaceWitnessIsOutside(
        PolyhedralBoundedSolid solidARef,
        PolyhedralBoundedSolid solidBRef,
        PolyhedralBoundedSolidFaceGeometry[] planesB)
    {
        int i;

        for ( i = 0; i < solidARef.getPolygonsList().size(); i++ ) {
            Vector3Dd witness = faceInteriorWitness(
                solidARef.getPolygonsList().get(i));
            if ( witness != null &&
                 classifyPointAgainstSolid(solidBRef, planesB, witness) ==
                     Geometry.OUTSIDE ) {
                return true;
            }
        }
        return false;
    }

    /**
    A point strictly inside the face: the centroid of the first triangle of
    consecutive outer-loop vertices whose centroid the face classifies as
    INSIDE (holes and concave corners are rejected by that test).
    @return the witness, or null when no such triangle exists
    */
    /// BORROW: `faceRef`: valid during the call.
    static Vector3Dd faceInteriorWitness(_PolyhedralBoundedSolidFace faceRef)
    {
        /// ARENA: loop of the `boundariesList` of its face; released with the solid.
        _PolyhedralBoundedSolidLoop loopRef;
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef;
        /// OWN: used only in this method; released at its end.
        InfinitePlane plane;
        double eps = numericContext.bigEpsilon();

        if ( faceRef == null || faceRef.getBoundariesList().size() < 1 ) {
            return null;
        }
        plane = faceRef.getContainingPlane();
        loopRef = faceRef.getBoundariesList().get(0);
        if ( plane == null || loopRef == null ||
             loopRef.getBoundaryStartHalfEdge() == null ) {
            return null;
        }
        heRef = loopRef.getBoundaryStartHalfEdge();
        do {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge n1Ref = heRef.next();
            if ( n1Ref == null || n1Ref.next() == null ) {
                return null;
            }
            Vector3Dd c = heRef.getStartingVertex().getPosition()
                .add(n1Ref.getStartingVertex().getPosition())
                .add(n1Ref.next().getStartingVertex().getPosition())
                .multiply(1.0 / 3.0);
            if ( faceRef.testPointInside(c, eps, plane) == Geometry.INSIDE ) {
                return c;
            }
            heRef = n1Ref;
        } while ( heRef != loopRef.getBoundaryStartHalfEdge() );
        return null;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static boolean coplanarFaces(_PolyhedralBoundedSolidFace faceARef,
                                         _PolyhedralBoundedSolidFace faceBRef)
    {
        if ( faceARef == null || faceBRef == null ) {
            return false;
        }
        /// OWN: used only in this method; released at its end.
        InfinitePlane planeA = faceARef.getContainingPlane();
        /// OWN: used only in this method; released at its end.
        InfinitePlane planeB = faceBRef.getContainingPlane();
        if ( planeA == null || planeB == null ) {
            return false;
        }
        if ( !PolyhedralBoundedSolidNumericPolicy.unitVectorsParallel(
                 planeA.getNormal(), planeB.getNormal(), numericContext) ) {
            return false;
        }
        if ( faceBRef.getBoundariesList().size() < 1 ||
             faceBRef.getBoundariesList().get(0).getBoundaryStartHalfEdge() == null ) {
            return false;
        }

        return Math.abs(planeA.pointDistance(
            faceBRef.getBoundariesList().get(0).getBoundaryStartHalfEdge()
                .getStartingVertex().getPosition())) <= numericContext.bigEpsilon();
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static boolean partialCoplanarFaceAreaOverlap(
        _PolyhedralBoundedSolidFace faceARef,
        _PolyhedralBoundedSolidFace faceBRef)
    {
        if ( faceHasInteriorVertexOrEdgeMidpoint(faceARef, faceBRef) ||
             faceHasInteriorVertexOrEdgeMidpoint(faceBRef, faceARef) ) {
            return true;
        }

        return faceBoundariesCrossProperly(faceARef, faceBRef);
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static ArrayList<Vector3Dd> coplanarFaceIntersectionPolygon(
        _PolyhedralBoundedSolidFace faceARef,
        _PolyhedralBoundedSolidFace faceBRef)
    {
        ArrayList<Vector3Dd> points;

        points = new ArrayList<Vector3Dd>();
        appendFaceVerticesInsideOther(points, faceARef, faceBRef);
        appendFaceVerticesInsideOther(points, faceBRef, faceARef);
        appendBoundaryIntersections(points, faceARef, faceBRef);
        Vector3Dd planeNormalA = faceARef.getContainingPlane().getNormal();
        sortCoplanarPolygon(points, planeNormalA);

        if ( coplanarPolygonAreaMagnitude(points, planeNormalA) <=
             numericContext.bigEpsilon() * numericContext.bigEpsilon() ) {
            points.clear();
        }

        return points;
    }

    /// BORROW: `sourceRef`, `targetRef`: valid during the call.
    private static void appendFaceVerticesInsideOther(
        ArrayList<Vector3Dd> points,
        _PolyhedralBoundedSolidFace sourceRef,
        _PolyhedralBoundedSolidFace targetRef)
    {
        int i;

        for ( i = 0; i < sourceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = sourceRef.getBoundariesList().get(i);
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef;
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef;

            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge();
            heRef = startRef;
            do {
                if ( targetRef.testPointInside(heRef.getStartingVertex().getPosition(),
                         numericContext.bigEpsilon()) != Geometry.OUTSIDE ) {
                    appendUniquePoint(points, heRef.getStartingVertex().getPosition());
                }
                heRef = heRef.next();
            } while ( heRef != null && heRef != startRef );
        }
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static void appendBoundaryIntersections(
        ArrayList<Vector3Dd> points,
        _PolyhedralBoundedSolidFace faceARef,
        _PolyhedralBoundedSolidFace faceBRef)
    {
        int i;
        int j;
        int dominantCoordinate = dominantCoordinateForFace(faceARef);

        for ( i = 0; i < faceARef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopARef = faceARef.getBoundariesList().get(i);
            if ( loopARef == null ) {
                continue;
            }
            for ( j = 0; j < faceBRef.getBoundariesList().size(); j++ ) {
                /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                _PolyhedralBoundedSolidLoop loopBRef = faceBRef.getBoundariesList().get(j);
                if ( loopBRef != null ) {
                    appendLoopIntersections(points, loopARef, loopBRef,
                        dominantCoordinate);
                }
            }
        }
    }

    /// BORROW: `loopARef`, `loopBRef`: valid during the call.
    private static void appendLoopIntersections(
        ArrayList<Vector3Dd> points,
        _PolyhedralBoundedSolidLoop loopARef,
        _PolyhedralBoundedSolidLoop loopBRef,
        int dominantCoordinate)
    {
        int i;
        int j;

        for ( i = 0; i < loopARef.getHalfEdgesList().size(); i++ ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heARef = loopARef.getHalfEdgesList().get(i);
            if ( heARef == null || heARef.next() == null ) {
                continue;
            }
            for ( j = 0; j < loopBRef.getHalfEdgesList().size(); j++ ) {
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge heBRef =
                    loopBRef.getHalfEdgesList().get(j);
                if ( heBRef == null || heBRef.next() == null ) {
                    continue;
                }
                appendSegmentIntersection(points, heARef, heBRef,
                    dominantCoordinate);
            }
        }
    }

    /// BORROW: `heARef`, `heBRef`: valid during the call.
    private static void appendSegmentIntersection(
        ArrayList<Vector3Dd> points,
        _PolyhedralBoundedSolidHalfEdge heARef,
        _PolyhedralBoundedSolidHalfEdge heBRef,
        int dominantCoordinate)
    {
        Vector2Dd a1 = projectPointTo2D(heARef.getStartingVertex().getPosition(),
            dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heARef.next().getStartingVertex().getPosition(),
            dominantCoordinate);
        Vector2Dd b1 = projectPointTo2D(heBRef.getStartingVertex().getPosition(),
            dominantCoordinate);
        Vector2Dd b2 = projectPointTo2D(heBRef.next().getStartingVertex().getPosition(),
            dominantCoordinate);
        double den;
        double t;
        Vector2Dd da;
        Vector2Dd db;
        Vector2Dd ba;

        if ( !segmentsCrossProperly2D(a1, a2, b1, b2) ) {
            return;
        }

        da = new Vector2Dd(a2.x() - a1.x(), a2.y() - a1.y());
        db = new Vector2Dd(b2.x() - b1.x(), b2.y() - b1.y());
        ba = new Vector2Dd(b1.x() - a1.x(), b1.y() - a1.y());
        den = cross2D(da, db);
        if ( Math.abs(den) <= numericContext.bigEpsilon() ) {
            return;
        }

        t = cross2D(ba, db) / den;
        appendUniquePoint(points, heARef.getStartingVertex().getPosition().add(
            heARef.next().getStartingVertex().getPosition()
                .subtract(heARef.getStartingVertex().getPosition()).multiply(t)));
    }

    private static double cross2D(Vector2Dd a, Vector2Dd b)
    {
        return a.x()*b.y() - a.y()*b.x();
    }

    private static void appendUniquePoint(ArrayList<Vector3Dd> points,
                                          Vector3Dd point)
    {
        int i;

        for ( i = 0; i < points.size(); i++ ) {
            if ( PolyhedralBoundedSolidNumericPolicy.pointsCoincident(
                    points.get(i), point, numericContext) ) {
                return;
            }
        }
        points.add(new Vector3Dd(point));
    }

    private static void sortCoplanarPolygon(ArrayList<Vector3Dd> points,
                                            Vector3Dd normal)
    {
        Vector3Dd center;
        Vector3Dd u;
        Vector3Dd v;
        Vector3Dd n;
        int i;

        if ( points.size() < 3 ) {
            return;
        }

        center = new Vector3Dd();
        for ( i = 0; i < points.size(); i++ ) {
            center = center.add(points.get(i));
        }
        center = center.multiply(1.0 / points.size());

        n = new Vector3Dd(normal).normalized();
        u = points.get(0).subtract(center);
        if ( u.length() <= numericContext.bigEpsilon() ) {
            return;
        }
        u = u.normalized();
        v = n.crossProduct(u).normalized();

        final Vector3Dd sortCenter = center;
        final Vector3Dd sortU = u;
        final Vector3Dd sortV = v;
        Collections.sort(points, (p1, p2) -> {
            Vector3Dd d1 = p1.subtract(sortCenter);
            Vector3Dd d2 = p2.subtract(sortCenter);
            double a1 = Math.atan2(d1.dotProduct(sortV),
                d1.dotProduct(sortU));
            double a2 = Math.atan2(d2.dotProduct(sortV),
                d2.dotProduct(sortU));
            return Double.compare(a1, a2);
        });
    }

    private static double coplanarPolygonAreaMagnitude(
        ArrayList<Vector3Dd> points,
        Vector3Dd normal)
    {
        Vector3Dd accumulator;
        int i;

        if ( points.size() < 3 ) {
            return 0.0;
        }

        accumulator = new Vector3Dd();
        for ( i = 0; i < points.size(); i++ ) {
            Vector3Dd p = points.get(i);
            Vector3Dd q = points.get((i+1)%points.size());
            accumulator = accumulator.add(p.crossProduct(q));
        }

        return Math.abs(accumulator.dotProduct(normal.normalized())) * 0.5;
    }

    private static double polygonArea(ArrayList<Vector3Dd> points)
    {
        double nx = 0.0;
        double ny = 0.0;
        double nz = 0.0;
        int i;

        for ( i = 0; i < points.size(); i++ ) {
            Vector3Dd p = points.get(i);
            Vector3Dd q = points.get((i + 1) % points.size());
            nx += (p.y() - q.y()) * (p.z() + q.z());
            ny += (p.z() - q.z()) * (p.x() + q.x());
            nz += (p.x() - q.x()) * (p.y() + q.y());
        }
        return 0.5 * Math.sqrt(nx * nx + ny * ny + nz * nz);
    }

    /// OWN (return): new solid; the caller holds it.
    private static PolyhedralBoundedSolid createLaminaFromPolygon(
        ArrayList<Vector3Dd> points)
    {
        /// OWN: returned to the caller.
        PolyhedralBoundedSolid solid;
        int i;

        solid = new PolyhedralBoundedSolid();
        if ( points.size() < 3 ) {
            return solid;
        }

        PolyhedralBoundedSolidEulerOperators.mvfs(solid, points.get(0), 1, 1);
        for ( i = 1; i < points.size(); i++ ) {
            PolyhedralBoundedSolidEulerOperators.smev(solid, 1, i, i+1, points.get(i));
        }
        PolyhedralBoundedSolidEulerOperators.smef(solid, 1, points.size(), 1, 2);
        return solid;
    }

    /// BORROW: `sourceRef`, `targetRef`: valid during the call.
    private static boolean faceHasInteriorVertexOrEdgeMidpoint(
        _PolyhedralBoundedSolidFace sourceRef,
        _PolyhedralBoundedSolidFace targetRef)
    {
        int i;

        for ( i = 0; i < sourceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = sourceRef.getBoundariesList().get(i);
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge startRef;
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heRef;

            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                continue;
            }
            startRef = loopRef.getBoundaryStartHalfEdge();
            heRef = startRef;
            do {
                if ( targetRef.testPointInside(heRef.getStartingVertex().getPosition(),
                         numericContext.bigEpsilon()) == Geometry.INSIDE ) {
                    return true;
                }
                if ( heRef.next() != null ) {
                    Vector3Dd midpoint = heRef.getStartingVertex().getPosition().add(
                        heRef.next().getStartingVertex().getPosition()
                            .subtract(heRef.getStartingVertex().getPosition())
                            .multiply(0.5));
                    if ( targetRef.testPointInside(midpoint,
                             numericContext.bigEpsilon()) ==
                         Geometry.INSIDE ) {
                        return true;
                    }
                }
                heRef = heRef.next();
            } while ( heRef != null && heRef != startRef );
        }

        return false;
    }

    /// BORROW: `faceARef`, `faceBRef`: valid during the call.
    private static boolean faceBoundariesCrossProperly(
        _PolyhedralBoundedSolidFace faceARef,
        _PolyhedralBoundedSolidFace faceBRef)
    {
        int i;
        int j;
        int dominantCoordinate = dominantCoordinateForFace(faceARef);

        for ( i = 0; i < faceARef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopARef = faceARef.getBoundariesList().get(i);
            if ( loopARef == null ) {
                continue;
            }
            for ( j = 0; j < faceBRef.getBoundariesList().size(); j++ ) {
                /// ARENA: loop of the `boundariesList` of its face; released with the solid.
                _PolyhedralBoundedSolidLoop loopBRef = faceBRef.getBoundariesList().get(j);
                if ( loopBRef != null &&
                     loopsCrossProperly(loopARef, loopBRef, dominantCoordinate) ) {
                    return true;
                }
            }
        }

        return false;
    }

    /// BORROW: `loopARef`, `loopBRef`: valid during the call.
    private static boolean loopsCrossProperly(_PolyhedralBoundedSolidLoop loopARef,
                                              _PolyhedralBoundedSolidLoop loopBRef,
                                              int dominantCoordinate)
    {
        int i;
        int j;

        for ( i = 0; i < loopARef.getHalfEdgesList().size(); i++ ) {
            /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
            _PolyhedralBoundedSolidHalfEdge heARef = loopARef.getHalfEdgesList().get(i);
            if ( heARef == null || heARef.next() == null ) {
                continue;
            }
            Vector2Dd a1 = projectPointTo2D(heARef.getStartingVertex().getPosition(),
                dominantCoordinate);
            Vector2Dd a2 = projectPointTo2D(heARef.next().getStartingVertex().getPosition(),
                dominantCoordinate);

            for ( j = 0; j < loopBRef.getHalfEdgesList().size(); j++ ) {
                /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
                _PolyhedralBoundedSolidHalfEdge heBRef =
                    loopBRef.getHalfEdgesList().get(j);
                if ( heBRef == null || heBRef.next() == null ) {
                    continue;
                }
                Vector2Dd b1 = projectPointTo2D(heBRef.getStartingVertex().getPosition(),
                    dominantCoordinate);
                Vector2Dd b2 = projectPointTo2D(
                    heBRef.next().getStartingVertex().getPosition(), dominantCoordinate);
                if ( segmentsCrossProperly2D(a1, a2, b1, b2) ) {
                    return true;
                }
            }
        }

        return false;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static int dominantCoordinateForFace(_PolyhedralBoundedSolidFace faceRef)
    {
        Vector3Dd n = faceRef.getContainingPlane().getNormal();

        if ( Math.abs(n.x()) >= Math.abs(n.y()) &&
             Math.abs(n.x()) >= Math.abs(n.z()) ) {
            return 1;
        }
        if ( Math.abs(n.y()) >= Math.abs(n.x()) &&
             Math.abs(n.y()) >= Math.abs(n.z()) ) {
            return 2;
        }
        return 3;
    }

    private static Vector2Dd projectPointTo2D(Vector3Dd in,
                                             int dominantCoordinate)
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
        return (b.x()-a.x())*(c.y()-a.y()) -
            (b.y()-a.y())*(c.x()-a.x());
    }

    private static boolean segmentsCrossProperly2D(Vector2Dd a1, Vector2Dd a2,
                                                   Vector2Dd b1, Vector2Dd b2)
    {
        double o1 = orientation2D(a1, a2, b1);
        double o2 = orientation2D(a1, a2, b2);
        double o3 = orientation2D(b1, b2, a1);
        double o4 = orientation2D(b1, b2, a2);
        double tolerance = PolyhedralBoundedSolidNumericPolicy
            .orientationTolerance2D(a1, a2, b1, numericContext);

        tolerance = Math.max(tolerance, PolyhedralBoundedSolidNumericPolicy
            .orientationTolerance2D(a1, a2, b2, numericContext));
        tolerance = Math.max(tolerance, PolyhedralBoundedSolidNumericPolicy
            .orientationTolerance2D(b1, b2, a1, numericContext));
        tolerance = Math.max(tolerance, PolyhedralBoundedSolidNumericPolicy
            .orientationTolerance2D(b1, b2, a2, numericContext));

        return (o1 > tolerance && o2 < -tolerance ||
                o1 < -tolerance && o2 > tolerance) &&
               (o3 > tolerance && o4 < -tolerance ||
                o3 < -tolerance && o4 > tolerance);
    }
}
