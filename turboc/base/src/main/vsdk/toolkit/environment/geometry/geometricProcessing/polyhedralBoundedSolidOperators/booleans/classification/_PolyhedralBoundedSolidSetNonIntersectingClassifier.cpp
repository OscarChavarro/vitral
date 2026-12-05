//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"

typedef _PolyhedralBoundedSolidSetNonIntersectingClassifier Classifier;

//= Face planes holder ==============================================

/**
Precomputes the containing plane and the bounding box of every face of
`solid`, indexed by face position. Point classification tests many
points against the same unmutated solid, so computing each plane once
(instead of once per point per face) removes the dominant
Newell/tolerance-context recompute from the hot path, and the box skips
the point-in-face test for points far from the face (Stage G). The
holder is only valid while `solid` is not mutated.
C++ port note: Java's precomputeFacePlanes returns an array; this holder
owns the snapshots.
*/
Classifier::FacePlanes::FacePlanes(PolyhedralBoundedSolid* solid)
{
    if ( solid == 0 ) {
        return;
    }
    PolyhedralBoundedSolidFaceGeometry::of(solid, geometry);
}

Classifier::FacePlanes::~FacePlanes()
{
    PolyhedralBoundedSolidFaceGeometry::dispose(geometry);
}

const Classifier::FaceGeometryList& Classifier::FacePlanes::all() const
{
    return geometry;
}

Classifier::_PolyhedralBoundedSolidSetNonIntersectingClassifier()
{
}

//= Point and solid classification ==================================

/**
Lamina policy for the intersection of solids that share part of a face
and nothing else (STACKED_BLOCKS): the shared part is returned as
laminae, zero volume, valid and easy to display, not as the regularised
empty set. A contact whose area is below the collapsed face threshold
gives no lamina: a collapsed lamina is not a valid result (see
_GeometricCollapsedLaminaStrategy).

The laminae are an addition to the regularised answer, so they are
given only when they are a valid solid. `outRes` stays empty when a
shared part is not the intersection of two convex faces, or when two
laminae touch each other.

This is part of the "no intersections found" resolution of the
pipeline ([MANT1988] 15.4).
*/
void Classifier::appendContactLaminae(PolyhedralBoundedSolid* inSolidA,
    PolyhedralBoundedSolid* inSolidB, PolyhedralBoundedSolid* outRes)
{
    PolyhedralBoundedSolid laminae;
    String message;
    int i;
    int j;

<<<<<<< Updated upstream
    for ( i = 0; i < inSolidA->getPolygonsList().size(); i++ ) {
        _PolyhedralBoundedSolidFace* faceA =
            inSolidA->getPolygonsList().get(i);
        for ( j = 0; j < inSolidB->getPolygonsList().size(); j++ ) {
            _PolyhedralBoundedSolidFace* faceB =
                inSolidB->getPolygonsList().get(j);
            if ( !coplanarFaces(faceA, faceB) ||
                 !partialCoplanarFaceAreaOverlap(faceA, faceB) ) {
                continue;
            }
            if ( !isConvex(faceA) || !isConvex(faceB) ) {
                return;
            }
            Polygon polygon = coplanarFaceIntersectionPolygon(faceA, faceB);
            if ( polygonArea(polygon) >=
                 PolyhedralBoundedSolidGeometricValidator
                     ::collapsedFaceAreaThreshold(numericContext) ) {
                PolyhedralBoundedSolid* lamina =
                    createLaminaFromPolygon(polygon);
                laminae.merge(lamina);
                // After merge the lamina is an empty shell
                delete lamina;
            }
=======
    for ( i = 0; i < contactPolygons.size(); i++ ) {
        if ( polygonArea(contactPolygons.get(i)) <
             PolyhedralBoundedSolidGeometricValidator
                 ::collapsedFaceAreaThreshold(numericContext) ) {
            continue;
        }
        PolyhedralBoundedSolid* lamina =
            createLaminaFromPolygon(contactPolygons.get(i));
        if ( lamina->getPolygonsList().size() > 0 ) {
            outRes->merge(lamina);
>>>>>>> Stashed changes
        }
    }
    if ( laminae.getPolygonsList().size() > 0 &&
         !_PolyhedralBoundedSolidSetOperator::findNonManifoldContact(
             &laminae, message) &&
         PolyhedralBoundedSolidGeometricValidator
             ::validateFaceIntersectionsStrict(&laminae, &message) ) {
        outRes->merge(&laminae);
    }
}

/** True for a face with one loop that turns only to the left. */
BOOLEAN Classifier::isConvex(_PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidLoop* loop = face->boundariesList.get(0);
    Vector3Dd normal = face->containingPlaneNormal();
    int i;

    if ( face->boundariesList.size() != 1 ) {
        return FALSE;
    }
    for ( i = 0; i < loop->halfEdgesList.size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* he = loop->halfEdgesList.get(i);
        Vector3Dd p = he->startingVertex->position;
        Vector3Dd previous = he->previous()->startingVertex->position;
        Vector3Dd next = he->next()->startingVertex->position;
        Vector3Dd in = p.subtract(previous);
        if ( in.crossProduct(next.subtract(p)).dotProduct(normal) <
             -numericContext.bigEpsilon() * in.length() ) {
            return FALSE;
        }
    }
    return TRUE;
}

int Classifier::classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
    const FaceGeometryList& facePlanes,
    const Vector3Dd& point)
{
    return classifyPointAgainstSolid(solid, facePlanes, point,
        numericContext.bigEpsilon());
}

int Classifier::classifyPointAgainstSolid(PolyhedralBoundedSolid* solid,
    const FaceGeometryList& facePlanes,
    const Vector3Dd& point, double surfaceTolerance)
{
    long int i;
    int j;
    _PolyhedralBoundedSolidFace* face;
    double eps = numericContext.bigEpsilon();
    int insideVotes = 0;
    int outsideVotes = 0;

    if ( solid == 0 || solid->getPolygonsList().size() < 1 ) {
        return Geometry::OUTSIDE;
    }

    for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
        face = solid->getPolygonsList().get(i);
        InfinitePlane* facePlane = facePlanes.get(i)->getPlane();
        if ( facePlane == 0 ) {
            continue;
        }
<<<<<<< Updated upstream
        if ( fabs(facePlane->pointDistance(point)) <=
                 surfaceTolerance &&
             !facePlanes.get(i)->projectionExcludes(point,
                 surfaceTolerance) &&
             face->testPointInside(point, surfaceTolerance, facePlane) !=
=======
        if ( fabs(facePlane->pointDistance(point)) <= eps &&
             !facePlanes.get(i)->projectionExcludes(point, eps) ) {
            if ( face->testPointInside(point, eps, facePlane) !=
>>>>>>> Stashed changes
                 Geometry::OUTSIDE ) {
            return Geometry::LIMIT;
        }
    }

    Vector3Dd dirs[3] = {
        Vector3Dd(1.0, 0.371, 0.137),
        Vector3Dd(0.193, 1.0, 0.417),
        Vector3Dd(0.217, 0.173, 1.0)
    };

    for ( j = 0; j < 3; j++ ) {
        int hits = 0;
        BOOLEAN ambiguous = FALSE;
        ArrayList<double> distances;
        Ray ray(point, dirs[j]);

        for ( i = 0; i < solid->getPolygonsList().size(); i++ ) {
            face = solid->getPolygonsList().get(i);
            InfinitePlane* facePlane = facePlanes.get(i)->getPlane();
            if ( facePlane == 0 ) {
                ambiguous = TRUE;
                break;
            }
            Ray rayHit(ray);
            Ray* hit = facePlane->doIntersectionFirstHit(rayHit);
            if ( hit == 0 ) {
                continue;
            }
            double t = hit->getT();
            Vector3Dd pi = hit->getOrigin().add(hit->getDirection().multiply(t));
            delete hit;
            if ( t <= eps ) {
                continue;
            }

            if ( facePlanes.get(i)->projectionExcludes(pi, eps) ) {
                continue;
            }
            int status = face->testPointInside(pi, eps, facePlane);
            if ( status == Geometry::LIMIT ) {
                ambiguous = TRUE;
                break;
            }
            if ( status == Geometry::INSIDE ) {
                BOOLEAN duplicated = FALSE;
                long k;
                for ( k = 0; k < distances.size(); k++ ) {
                    if ( fabs(distances.get(k) - t) <= eps ) {
                        duplicated = TRUE;
                        break;
                    }
                }
                if ( !duplicated ) {
                    distances.add(t);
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
        return Geometry::INSIDE;
    }
    if ( outsideVotes > insideVotes ) {
        return Geometry::OUTSIDE;
    }
    return Geometry::LIMIT;
}

/**
Witness test used to tell a right empty result from a lost solid
(Fable5.2Analysis.md Stage F step 4): true when some point is interior
to both solids, so their intersection cannot be empty. The operands
must be intact (not consumed by a set operation).
*/
BOOLEAN Classifier::interiorsOverlap(PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidA, solidB);
    setNumericContext(&context);
    return hasConfirmedInteriorOverlap(solidA, solidB);
}

/**
Witness test for A \ B: true when a vertex or a face interior witness
of `solidA` lies strictly outside `solidB`. A boundary point of A
outside B has interior points of A around it that are outside B, so
A \ B cannot be empty. (The converse does not hold, so a false answer
proves nothing.)
*/
BOOLEAN Classifier::hasBoundaryPointOutside(PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB)
{
    long i;

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidA, solidB);
    setNumericContext(&context);
    FacePlanes planesB(solidB);
    for ( i = 0; i < solidA->getVerticesList().size(); i++ ) {
        if ( classifyPointAgainstSolid(solidB, planesB.all(),
                 solidA->getVerticesList().get(i)->position) ==
             Geometry::OUTSIDE ) {
            return TRUE;
        }
    }
    return someFaceWitnessIsOutside(solidA, solidB, planesB.all());
}

/**
True when some point is strictly inside both solids. Decided from the
boundaries by `_PolyhedralBoundedSolidInteriorOverlap`, without
sampling.
*/
BOOLEAN Classifier::hasConfirmedInteriorOverlap(
    PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB)
{
    return _PolyhedralBoundedSolidInteriorOverlap::interiorsOverlap(
        solidA, solidB);
}

BOOLEAN Classifier::someFaceWitnessIsOutside(
    PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB,
    const FaceGeometryList& planesB)
{
    long i;

    for ( i = 0; i < solidA->getPolygonsList().size(); i++ ) {
        Vector3Dd witness;
        if ( faceInteriorWitness(solidA->getPolygonsList().get(i), witness) &&
             classifyPointAgainstSolid(solidB, planesB, witness) ==
                 Geometry::OUTSIDE ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
A point strictly inside the face: the centroid of the first triangle of
consecutive outer-loop vertices whose centroid the face classifies as
INSIDE (holes and concave corners are rejected by that test).
C++ port note: Java returns the witness or null; here the witness goes to
`out` and the return value tells whether it exists.
@return true when the witness exists
*/
BOOLEAN Classifier::faceInteriorWitness(_PolyhedralBoundedSolidFace* face,
    Vector3Dd& out)
{
    _PolyhedralBoundedSolidLoop* loop;
    _PolyhedralBoundedSolidHalfEdge* he;
    InfinitePlane* plane;
    double eps = numericContext.bigEpsilon();
    BOOLEAN found = FALSE;

    if ( face == 0 || face->boundariesList.size() < 1 ) {
        return FALSE;
    }
    plane = face->getContainingPlane();
    loop = face->boundariesList.get(0);
    if ( plane == 0 || loop == 0 ||
         loop->boundaryStartHalfEdge == 0 ) {
        delete plane;
        return FALSE;
    }
    he = loop->boundaryStartHalfEdge;
    do {
        _PolyhedralBoundedSolidHalfEdge* n1 = he->next();
        if ( n1 == 0 || n1->next() == 0 ) {
            break;
        }
        Vector3Dd c = he->startingVertex->position
            .add(n1->startingVertex->position)
            .add(n1->next()->startingVertex->position)
            .multiply(1.0 / 3.0);
        if ( face->testPointInside(c, eps, plane) == Geometry::INSIDE ) {
            out = c;
            found = TRUE;
            break;
        }
        he = n1;
    } while ( he != loop->boundaryStartHalfEdge );
    delete plane;
    return found;
}

<<<<<<< Updated upstream
=======
int Classifier::classifyNoIntersectionRelation(int aInB, int bInA)
{
    if ( aInB == Geometry::INSIDE ) {
        return NO_INT_RELATION_A_IN_B;
    }
    if ( bInA == Geometry::INSIDE ) {
        return NO_INT_RELATION_B_IN_A;
    }
    if ( aInB == Geometry::LIMIT || bInA == Geometry::LIMIT ) {
        return NO_INT_RELATION_TOUCHING;
    }
    return NO_INT_RELATION_DISJOINT;
}

BOOLEAN Classifier::hasProperEdgeFaceIntersection(
    PolyhedralBoundedSolid* current,
    PolyhedralBoundedSolid* other)
{
    long int i;
    long int j;
    _PolyhedralBoundedSolidEdge* edge;
    _PolyhedralBoundedSolidFace* face;
    _PolyhedralBoundedSolidVertex* v1;
    _PolyhedralBoundedSolidVertex* v2;
    double d1;
    double d2;
    double d3;
    double t;
    int s1;
    int s2;
    Vector3Dd p;

    if ( current == 0 || other == 0 ) {
        return FALSE;
    }

    FacePlanes otherFaces(other);
    for ( i = 0; i < current->getEdgesList().size(); i++ ) {
        edge = current->getEdgesList().get(i);
        if ( edge == 0 || edge->rightHalf == 0 || edge->leftHalf == 0 ) {
            continue;
        }
        v1 = edge->rightHalf->startingVertex;
        v2 = edge->leftHalf->startingVertex;
        if ( v1 == 0 || v2 == 0 ) {
            continue;
        }

        for ( j = 0; j < other->getPolygonsList().size(); j++ ) {
            face = other->getPolygonsList().get(j);
            if ( face == 0 ) {
                continue;
            }
            InfinitePlane* facePlane = otherFaces.all().get(j)->getPlane();
            if ( facePlane == 0 ) {
                continue;
            }

            d1 = facePlane->pointDistance(v1->position);
            d2 = facePlane->pointDistance(v2->position);
            s1 = compareToZero(d1);
            s2 = compareToZero(d2);

            if ( !((s1 == -1 && s2 == 1) || (s1 == 1 && s2 == -1)) ) {
                continue;
            }

            t = d1 / (d1 - d2);
            p = v1->position.add(
                v2->position.subtract(v1->position).multiply(t));
            d3 = facePlane->pointDistance(p);
            if ( compareToZero(d3) != 0 ) {
                continue;
            }

            if ( pointInFace(face, p) == Geometry::INSIDE ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

>>>>>>> Stashed changes
//= Coplanar faces overlap ==========================================

BOOLEAN Classifier::coplanarFaces(_PolyhedralBoundedSolidFace* faceA,
    _PolyhedralBoundedSolidFace* faceB)
{
    if ( faceA == 0 || faceB == 0 ) {
        return FALSE;
    }
    InfinitePlane* planeA = faceA->getContainingPlane();
    InfinitePlane* planeB = faceB->getContainingPlane();
    BOOLEAN coplanar = FALSE;

    if ( planeA != 0 && planeB != 0 &&
         PolyhedralBoundedSolidNumericPolicy::unitVectorsParallel(
             planeA->getNormal(), planeB->getNormal(), numericContext) &&
         faceB->boundariesList.size() >= 1 &&
         faceB->boundariesList.get(0)->boundaryStartHalfEdge != 0 ) {
        coplanar = fabs(planeA->pointDistance(
            faceB->boundariesList.get(0)->boundaryStartHalfEdge
                ->startingVertex->position)) <= numericContext.bigEpsilon();
    }
    delete planeA;
    delete planeB;
    return coplanar;
}

BOOLEAN Classifier::partialCoplanarFaceAreaOverlap(
    _PolyhedralBoundedSolidFace* faceA,
    _PolyhedralBoundedSolidFace* faceB)
{
    if ( faceHasInteriorVertexOrEdgeMidpoint(faceA, faceB) ||
         faceHasInteriorVertexOrEdgeMidpoint(faceB, faceA) ) {
        return TRUE;
    }

    return faceBoundariesCrossProperly(faceA, faceB);
}

Classifier::Polygon Classifier::coplanarFaceIntersectionPolygon(
    _PolyhedralBoundedSolidFace* faceA,
    _PolyhedralBoundedSolidFace* faceB)
{
    Polygon points;

    appendFaceVerticesInsideOther(points, faceA, faceB);
    appendFaceVerticesInsideOther(points, faceB, faceA);
    appendBoundaryIntersections(points, faceA, faceB);
    InfinitePlane* planeA = faceA->getContainingPlane();
    Vector3Dd planeNormalA = planeA->getNormal();
    delete planeA;
    sortCoplanarPolygon(points, planeNormalA);

    if ( coplanarPolygonAreaMagnitude(points, planeNormalA) <=
         numericContext.bigEpsilon() * numericContext.bigEpsilon() ) {
        points.clear();
    }

    return points;
}

void Classifier::appendFaceVerticesInsideOther(
    Polygon& points,
    _PolyhedralBoundedSolidFace* source,
    _PolyhedralBoundedSolidFace* target)
{
    long int i;

    for ( i = 0; i < source->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = source->boundariesList.get(i);
        _PolyhedralBoundedSolidHalfEdge* start;
        _PolyhedralBoundedSolidHalfEdge* he;

        if ( loop == 0 || loop->boundaryStartHalfEdge == 0 ) {
            continue;
        }
        start = loop->boundaryStartHalfEdge;
        he = start;
        do {
            if ( target->testPointInside(he->startingVertex->position,
                     numericContext.bigEpsilon()) != Geometry::OUTSIDE ) {
                appendUniquePoint(points, he->startingVertex->position);
            }
            he = he->next();
        } while ( he != 0 && he != start );
    }
}

void Classifier::appendBoundaryIntersections(
    Polygon& points,
    _PolyhedralBoundedSolidFace* faceA,
    _PolyhedralBoundedSolidFace* faceB)
{
    long int i;
    long int j;
    int dominantCoordinate = dominantCoordinateForFace(faceA);

    for ( i = 0; i < faceA->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loopA = faceA->boundariesList.get(i);
        if ( loopA == 0 ) {
            continue;
        }
        for ( j = 0; j < faceB->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loopB = faceB->boundariesList.get(j);
            if ( loopB != 0 ) {
                appendLoopIntersections(points, loopA, loopB,
                    dominantCoordinate);
            }
        }
    }
}

void Classifier::appendLoopIntersections(
    Polygon& points,
    _PolyhedralBoundedSolidLoop* loopA,
    _PolyhedralBoundedSolidLoop* loopB,
    int dominantCoordinate)
{
    long int i;
    long int j;

    for ( i = 0; i < loopA->halfEdgesList.size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* heA = loopA->halfEdgesList.get(i);
        if ( heA == 0 || heA->next() == 0 ) {
            continue;
        }
        for ( j = 0; j < loopB->halfEdgesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* heB = loopB->halfEdgesList.get(j);
            if ( heB == 0 || heB->next() == 0 ) {
                continue;
            }
            appendSegmentIntersection(points, heA, heB, dominantCoordinate);
        }
    }
}

void Classifier::appendSegmentIntersection(
    Polygon& points,
    _PolyhedralBoundedSolidHalfEdge* heA,
    _PolyhedralBoundedSolidHalfEdge* heB,
    int dominantCoordinate)
{
    Vector2Dd a1 = projectPointTo2D(heA->startingVertex->position,
        dominantCoordinate);
    Vector2Dd a2 = projectPointTo2D(heA->next()->startingVertex->position,
        dominantCoordinate);
    Vector2Dd b1 = projectPointTo2D(heB->startingVertex->position,
        dominantCoordinate);
    Vector2Dd b2 = projectPointTo2D(heB->next()->startingVertex->position,
        dominantCoordinate);
    double den;
    double t;

    if ( !segmentsCrossProperly2D(a1, a2, b1, b2) ) {
        return;
    }

    Vector2Dd da(a2.x - a1.x, a2.y - a1.y);
    Vector2Dd db(b2.x - b1.x, b2.y - b1.y);
    Vector2Dd ba(b1.x - a1.x, b1.y - a1.y);
    den = cross2D(da, db);
    if ( fabs(den) <= numericContext.bigEpsilon() ) {
        return;
    }

    t = cross2D(ba, db) / den;
    appendUniquePoint(points, heA->startingVertex->position.add(
        heA->next()->startingVertex->position
            .subtract(heA->startingVertex->position).multiply(t)));
}

double Classifier::cross2D(const Vector2Dd& a, const Vector2Dd& b)
{
    return a.x*b.y - a.y*b.x;
}

void Classifier::appendUniquePoint(Polygon& points, const Vector3Dd& point)
{
    long i;

    for ( i = 0; i < points.size(); i++ ) {
        if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                points.get(i), point, numericContext) ) {
            return;
        }
    }
    points.add(point);
}

/**
Orders points by their angle around a center, in the plane spanned by the
`u` and `v` axes.
*/
class AngleAroundCenterOrder : public Comparator<Vector3Dd> {
public:
    const Vector3Dd& center;
    const Vector3Dd& u;
    const Vector3Dd& v;

    AngleAroundCenterOrder(const Vector3Dd& inCenter, const Vector3Dd& inU,
        const Vector3Dd& inV) : center(inCenter), u(inU), v(inV) {}

    int compare(const Vector3Dd& p1, const Vector3Dd& p2) const
    {
        Vector3Dd d1 = p1.subtract(center);
        Vector3Dd d2 = p2.subtract(center);
        double a1 = atan2(d1.dotProduct(v), d1.dotProduct(u));
        double a2 = atan2(d2.dotProduct(v), d2.dotProduct(u));
        return Double::compare(a1, a2);
    }
};

void Classifier::sortCoplanarPolygon(Polygon& points, const Vector3Dd& normal)
{
    Vector3Dd center;
    Vector3Dd u;
    Vector3Dd v;
    Vector3Dd n;
    long i;

    if ( points.size() < 3 ) {
        return;
    }

    for ( i = 0; i < points.size(); i++ ) {
        center = center.add(points.get(i));
    }
    center = center.multiply(1.0 / (double)points.size());

    n = normal.normalized();
    u = points.get(0).subtract(center);
    if ( u.length() <= numericContext.bigEpsilon() ) {
        return;
    }
    u = u.normalized();
    v = n.crossProduct(u).normalized();

    // As Java `Collections.sort`, a stable sort by angle around the center
    points.sort(AngleAroundCenterOrder(center, u, v));
}

double Classifier::coplanarPolygonAreaMagnitude(const Polygon& points,
    const Vector3Dd& normal)
{
    Vector3Dd accumulator;
    long i;

    if ( points.size() < 3 ) {
        return 0.0;
    }

    for ( i = 0; i < points.size(); i++ ) {
        const Vector3Dd& p = points.get(i);
        const Vector3Dd& q = points.get((i+1)%points.size());
        accumulator = accumulator.add(p.crossProduct(q));
    }

    return fabs(accumulator.dotProduct(normal.normalized())) * 0.5;
}

double Classifier::polygonArea(const Polygon& points)
{
    double nx = 0.0;
    double ny = 0.0;
    double nz = 0.0;
    long i;

    for ( i = 0; i < points.size(); i++ ) {
        Vector3Dd p = points.get(i);
        Vector3Dd q = points.get((i + 1) % points.size());
        nx += (p.y() - q.y()) * (p.z() + q.z());
        ny += (p.z() - q.z()) * (p.x() + q.x());
        nz += (p.x() - q.x()) * (p.y() + q.y());
    }
    return 0.5 * sqrt(nx * nx + ny * ny + nz * nz);
}

PolyhedralBoundedSolid* Classifier::createLaminaFromPolygon(
    const Polygon& points)
{
    PolyhedralBoundedSolid* solid;
    long i;

    solid = new PolyhedralBoundedSolid();
    if ( points.size() < 3 ) {
        return solid;
    }

    PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(0), 1, 1);
    for ( i = 1; i < points.size(); i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(solid, 1, (int)i,
            (int)i + 1, points.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, (int)points.size(),
        1, 2);
    return solid;
}

BOOLEAN Classifier::faceHasInteriorVertexOrEdgeMidpoint(
    _PolyhedralBoundedSolidFace* source,
    _PolyhedralBoundedSolidFace* target)
{
    long int i;

    for ( i = 0; i < source->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loop = source->boundariesList.get(i);
        _PolyhedralBoundedSolidHalfEdge* start;
        _PolyhedralBoundedSolidHalfEdge* he;

        if ( loop == 0 || loop->boundaryStartHalfEdge == 0 ) {
            continue;
        }
        start = loop->boundaryStartHalfEdge;
        he = start;
        do {
            if ( target->testPointInside(he->startingVertex->position,
                     numericContext.bigEpsilon()) == Geometry::INSIDE ) {
                return TRUE;
            }
            if ( he->next() != 0 ) {
                Vector3Dd midpoint = he->startingVertex->position.add(
                    he->next()->startingVertex->position
                        .subtract(he->startingVertex->position)
                        .multiply(0.5));
                if ( target->testPointInside(midpoint,
                         numericContext.bigEpsilon()) == Geometry::INSIDE ) {
                    return TRUE;
                }
            }
            he = he->next();
        } while ( he != 0 && he != start );
    }

    return FALSE;
}

BOOLEAN Classifier::faceBoundariesCrossProperly(
    _PolyhedralBoundedSolidFace* faceA,
    _PolyhedralBoundedSolidFace* faceB)
{
    long int i;
    long int j;
    int dominantCoordinate = dominantCoordinateForFace(faceA);

    for ( i = 0; i < faceA->boundariesList.size(); i++ ) {
        _PolyhedralBoundedSolidLoop* loopA = faceA->boundariesList.get(i);
        if ( loopA == 0 ) {
            continue;
        }
        for ( j = 0; j < faceB->boundariesList.size(); j++ ) {
            _PolyhedralBoundedSolidLoop* loopB = faceB->boundariesList.get(j);
            if ( loopB != 0 &&
                 loopsCrossProperly(loopA, loopB, dominantCoordinate) ) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

BOOLEAN Classifier::loopsCrossProperly(_PolyhedralBoundedSolidLoop* loopA,
    _PolyhedralBoundedSolidLoop* loopB,
    int dominantCoordinate)
{
    long int i;
    long int j;

    for ( i = 0; i < loopA->halfEdgesList.size(); i++ ) {
        _PolyhedralBoundedSolidHalfEdge* heA = loopA->halfEdgesList.get(i);
        if ( heA == 0 || heA->next() == 0 ) {
            continue;
        }
        Vector2Dd a1 = projectPointTo2D(heA->startingVertex->position,
            dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heA->next()->startingVertex->position,
            dominantCoordinate);

        for ( j = 0; j < loopB->halfEdgesList.size(); j++ ) {
            _PolyhedralBoundedSolidHalfEdge* heB = loopB->halfEdgesList.get(j);
            if ( heB == 0 || heB->next() == 0 ) {
                continue;
            }
            Vector2Dd b1 = projectPointTo2D(heB->startingVertex->position,
                dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(
                heB->next()->startingVertex->position, dominantCoordinate);
            if ( segmentsCrossProperly2D(a1, a2, b1, b2) ) {
                return TRUE;
            }
        }
    }

    return FALSE;
}

int Classifier::dominantCoordinateForFace(_PolyhedralBoundedSolidFace* face)
{
    InfinitePlane* plane = face->getContainingPlane();
    Vector3Dd n = plane->getNormal();
    delete plane;

    if ( fabs(n.x()) >= fabs(n.y()) &&
         fabs(n.x()) >= fabs(n.z()) ) {
        return 1;
    }
    if ( fabs(n.y()) >= fabs(n.x()) &&
         fabs(n.y()) >= fabs(n.z()) ) {
        return 2;
    }
    return 3;
}

Vector2Dd Classifier::projectPointTo2D(const Vector3Dd& in,
    int dominantCoordinate)
{
    if ( dominantCoordinate == 1 ) {
        return Vector2Dd(in.y(), in.z());
    }
    if ( dominantCoordinate == 2 ) {
        return Vector2Dd(in.x(), in.z());
    }
    return Vector2Dd(in.x(), in.y());
}

double Classifier::orientation2D(const Vector2Dd& a, const Vector2Dd& b,
    const Vector2Dd& c)
{
    return (b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x);
}

BOOLEAN Classifier::segmentsCrossProperly2D(const Vector2Dd& a1,
    const Vector2Dd& a2, const Vector2Dd& b1, const Vector2Dd& b2)
{
    double o1 = orientation2D(a1, a2, b1);
    double o2 = orientation2D(a1, a2, b2);
    double o3 = orientation2D(b1, b2, a1);
    double o4 = orientation2D(b1, b2, a2);
    double tolerance = PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(a1, a2, b1, numericContext);

    tolerance = Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(a1, a2, b2, numericContext));
    tolerance = Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(b1, b2, a1, numericContext));
    tolerance = Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(b1, b2, a2, numericContext));

    return ((o1 > tolerance && o2 < -tolerance) ||
            (o1 < -tolerance && o2 > tolerance)) &&
           ((o3 > tolerance && o4 < -tolerance) ||
            (o3 < -tolerance && o4 > tolerance));
}
