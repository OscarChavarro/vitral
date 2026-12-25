//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include "java/lang/Math.h"
#include "java/util/Collections.h"
#include <cmath>

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetNonIntersectingClassifier Classifier;

//= Face planes holder ==============================================

/**
Precomputes the containing plane and the bounding box of every face of
`solidRef`, indexed by face position. Point classification tests many points
against the same unmutated solid, so computing each plane once (instead of
once per point per face) removes the dominant Newell/tolerance-context
recompute from the hot path, and the box skips the point-in-face test for
points far from the face (Stage G). Only valid while `solidRef` is not
mutated.

C++ port note: this holder is the Java `precomputeFacePlanes` array; it
frees the snapshots when it goes out of scope.
*/
Classifier::FacePlanes::FacePlanes(PolyhedralBoundedSolid* solidRef)
{
    if ( solidRef == 0 ) {
        return;
    }
    planes = PolyhedralBoundedSolidFaceGeometry::of(solidRef);
}

Classifier::FacePlanes::~FacePlanes()
{
    PolyhedralBoundedSolidFaceGeometry::release(planes);
}

const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>&
Classifier::FacePlanes::list() const
{
    return planes;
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
given only when they are a valid solid. `outResRef` stays empty when a
shared part is not the intersection of two convex faces, or when two
laminae touch each other.

This is part of the "no intersections found" resolution of the
pipeline ([MANT1988] 15.4).
*/
void Classifier::appendContactLaminae(PolyhedralBoundedSolid* inSolidARef,
    PolyhedralBoundedSolid* inSolidBRef, PolyhedralBoundedSolid* outResRef)
{
    PolyhedralBoundedSolid laminae;
    java::String message;
    int i;
    int j;

    for ( i = 0; i < inSolidARef->getPolygonsList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidFace* faceARef =
            inSolidARef->getPolygonsList().get(i);
        for ( j = 0; j < inSolidBRef->getPolygonsList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidFace* faceBRef =
                inSolidBRef->getPolygonsList().get(j);
            if ( !coplanarFaces(faceARef, faceBRef) ||
                 !partialCoplanarFaceAreaOverlap(faceARef, faceBRef) ) {
                continue;
            }
            if ( !isConvex(faceARef) || !isConvex(faceBRef) ) {
                return;
            }
            Polygon polygon = coplanarFaceIntersectionPolygon(faceARef, faceBRef);
            if ( polygonArea(polygon) >=
                 PolyhedralBoundedSolidGeometricValidator
                     ::collapsedFaceAreaThreshold(numericContext) ) {
                /// OWN: new solid that `merge` leaves empty; deleted here.
                PolyhedralBoundedSolid* lamina =
                    createLaminaFromPolygon(polygon);
                laminae.merge(lamina);
                // After merge the lamina is an empty shell
                delete lamina;
            }
        }
    }
    if ( laminae.getPolygonsList().size() > 0 &&
         !_PolyhedralBoundedSolidSetOperator::findNonManifoldContact(
             &laminae, &message) &&
         PolyhedralBoundedSolidGeometricValidator
             ::validateFaceIntersectionsStrict(&laminae, &message) ) {
        outResRef->merge(&laminae);
    }
}

/** True for a face with one loop that turns only to the left. */
bool Classifier::isConvex(_PolyhedralBoundedSolidFace* faceRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* loopRef = faceRef->getBoundariesList().get(0);
    Vector3Dd normal = faceRef->containingPlaneNormal();
    int i;

    if ( faceRef->getBoundariesList().size() != 1 ) {
        return false;
    }
    for ( i = 0; i < loopRef->getHalfEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef = loopRef->getHalfEdgesList().get(i);
        Vector3Dd p = heRef->getStartingVertex()->getPosition();
        Vector3Dd previous = heRef->previous()->getStartingVertex()->getPosition();
        Vector3Dd next = heRef->next()->getStartingVertex()->getPosition();
        Vector3Dd in = p.subtract(previous);
        if ( in.crossProduct(next.subtract(p)).dotProduct(normal) <
             -numericContext.bigEpsilon() * in.length() ) {
            return false;
        }
    }
    return true;
}

int Classifier::classifyPointAgainstSolid(PolyhedralBoundedSolid* solidRef,
    const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
    const Vector3Dd& point)
{
    return classifyPointAgainstSolid(solidRef, facePlanes, point,
        numericContext.bigEpsilon());
}

int Classifier::classifyPointAgainstSolid(PolyhedralBoundedSolid* solidRef,
    const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& facePlanes,
    const Vector3Dd& point, double surfaceTolerance)
{
    long int i;
    int j;
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace* faceRef;
    double eps = numericContext.bigEpsilon();
    int insideVotes = 0;
    int outsideVotes = 0;

    if ( solidRef == 0 || solidRef->getPolygonsList().size() < 1 ) {
        return Geometry::OUTSIDE;
    }

    for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
        faceRef = solidRef->getPolygonsList().get(i);
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
        /// function; never deleted here.
        InfinitePlane* facePlaneRef = facePlanes.get(i)->getPlane();
        if ( facePlaneRef == 0 ) {
            continue;
        }
        if ( std::fabs(facePlaneRef->pointDistance(point)) <=
                 surfaceTolerance &&
             !facePlanes.get(i)->projectionExcludes(point,
                 surfaceTolerance) &&
             faceRef->testPointInside(point, surfaceTolerance, facePlaneRef) !=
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
        bool ambiguous = false;
        java::ArrayList<double> distances;
        Ray ray(point, dirs[j]);

        for ( i = 0; i < solidRef->getPolygonsList().size(); i++ ) {
            faceRef = solidRef->getPolygonsList().get(i);
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
            /// function; never deleted here.
            InfinitePlane* facePlaneRef = facePlanes.get(i)->getPlane();
            if ( facePlaneRef == 0 ) {
                ambiguous = true;
                break;
            }
            Ray rayHit(ray);
            /// OWN: deleted in this function.
            Ray* hit = facePlaneRef->doIntersectionFirstHit(rayHit);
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

            int status = faceRef->testPointInside(pi, eps, facePlaneRef);
            if ( status == Geometry::LIMIT ) {
                ambiguous = true;
                break;
            }
            if ( status == Geometry::INSIDE ) {
                bool duplicated = false;
                size_t k;
                for ( k = 0; k < static_cast<size_t>(distances.size()); k++ ) {
                    if ( std::fabs(distances.get(k) - t) <= eps ) {
                        duplicated = true;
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
bool Classifier::interiorsOverlap(PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidARef, solidBRef);
    setNumericContext(&context);
    return hasConfirmedInteriorOverlap(solidARef, solidBRef);
}

/**
Witness test for A \ B: true when a vertex or a face interior witness
of `solidARef` lies strictly outside `solidBRef`. A boundary point of A
outside B has interior points of A around it that are outside B, so
A \ B cannot be empty. (The converse does not hold, so a false answer
proves nothing.)
*/
bool Classifier::hasBoundaryPointOutside(PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef)
{
    int i;

    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidARef, solidBRef);
    setNumericContext(&context);
    FacePlanes planesB(solidBRef);
    for ( i = 0; i < solidARef->getVerticesList().size(); i++ ) {
        if ( classifyPointAgainstSolid(solidBRef, planesB.list(),
                 solidARef->getVerticesList().get(i)->getPosition()) ==
             Geometry::OUTSIDE ) {
            return true;
        }
    }
    return someFaceWitnessIsOutside(solidARef, solidBRef, planesB.list());
}

/**
True when some point is strictly inside both solids. Decided from the
boundaries by `_PolyhedralBoundedSolidInteriorOverlap`, without sampling.
*/
bool Classifier::hasConfirmedInteriorOverlap(
    PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef)
{
    return _PolyhedralBoundedSolidInteriorOverlap::interiorsOverlap(
        solidARef, solidBRef);
}

bool Classifier::someFaceWitnessIsOutside(
    PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef,
    const java::ArrayList<PolyhedralBoundedSolidFaceGeometry*>& planesB)
{
    int i;

    for ( i = 0; i < solidARef->getPolygonsList().size(); i++ ) {
        Vector3Dd witness;
        if ( faceInteriorWitness(solidARef->getPolygonsList().get(i),
                 &witness) &&
             classifyPointAgainstSolid(solidBRef, planesB, witness) ==
                 Geometry::OUTSIDE ) {
            return true;
        }
    }
    return false;
}

/**
A point strictly inside the face: the centroid of the first triangle of
consecutive outer-loop vertices whose centroid the face classifies as
INSIDE (holes and concave corners are rejected by that test).
C++ port note: the Java null answer is a false return value.
@return true and the witness in `outRef`, or false when no such triangle
exists
*/
bool Classifier::faceInteriorWitness(_PolyhedralBoundedSolidFace* faceRef,
    Vector3Dd* outRef)
{
    /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidLoop* loopRef;
    /// BORROW: `n1Ref`, result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef;
    /// OWN: deleted in this function.
    InfinitePlane* plane;
    double eps = numericContext.bigEpsilon();

    if ( faceRef == 0 || faceRef->getBoundariesList().size() < 1 ) {
        return false;
    }
    plane = faceRef->getContainingPlane();
    loopRef = faceRef->getBoundariesList().get(0);
    if ( plane == 0 || loopRef == 0 ||
         loopRef->getBoundaryStartHalfEdge() == 0 ) {
        delete plane;
        return false;
    }
    heRef = loopRef->getBoundaryStartHalfEdge();
    do {
        /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this function; never
        /// deleted here.
        _PolyhedralBoundedSolidHalfEdge* n1Ref = heRef->next();
        if ( n1Ref == 0 || n1Ref->next() == 0 ) {
            delete plane;
            return false;
        }
        Vector3Dd c = heRef->getStartingVertex()->getPosition()
            .add(n1Ref->getStartingVertex()->getPosition())
            .add(n1Ref->next()->getStartingVertex()->getPosition())
            .multiply(1.0 / 3.0);
        if ( faceRef->testPointInside(c, eps, plane) == Geometry::INSIDE ) {
            delete plane;
            *outRef = c;
            return true;
        }
        heRef = n1Ref;
    } while ( heRef != loopRef->getBoundaryStartHalfEdge() );
    delete plane;
    return false;
}

//= Coplanar faces overlap ==========================================

bool Classifier::coplanarFaces(_PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef)
{
    if ( faceARef == 0 || faceBRef == 0 ) {
        return false;
    }
    /// OWN: deleted in this function.
    InfinitePlane* planeA = faceARef->getContainingPlane();
    /// OWN: deleted in this function.
    InfinitePlane* planeB = faceBRef->getContainingPlane();
    bool coplanar = false;

    if ( planeA != 0 && planeB != 0 &&
         PolyhedralBoundedSolidNumericPolicy::unitVectorsParallel(
             planeA->getNormal(), planeB->getNormal(), numericContext) &&
         faceBRef->getBoundariesList().size() >= 1 &&
         faceBRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge() != 0 ) {
        coplanar = std::fabs(planeA->pointDistance(
            faceBRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge()
                ->getStartingVertex()->getPosition())) <= numericContext.bigEpsilon();
    }
    delete planeA;
    delete planeB;
    return coplanar;
}

bool Classifier::partialCoplanarFaceAreaOverlap(
    _PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef)
{
    if ( faceHasInteriorVertexOrEdgeMidpoint(faceARef, faceBRef) ||
         faceHasInteriorVertexOrEdgeMidpoint(faceBRef, faceARef) ) {
        return true;
    }

    return faceBoundariesCrossProperly(faceARef, faceBRef);
}

Classifier::Polygon Classifier::coplanarFaceIntersectionPolygon(
    _PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef)
{
    Polygon points;

    appendFaceVerticesInsideOther(points, faceARef, faceBRef);
    appendFaceVerticesInsideOther(points, faceBRef, faceARef);
    appendBoundaryIntersections(points, faceARef, faceBRef);
    /// OWN: deleted in this function.
    InfinitePlane* planeA = faceARef->getContainingPlane();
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
    _PolyhedralBoundedSolidFace* sourceRef,
    _PolyhedralBoundedSolidFace* targetRef)
{
    long int i;

    for ( i = 0; i < sourceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = sourceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;

        if ( loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0 ) {
            continue;
        }
        startRef = loopRef->getBoundaryStartHalfEdge();
        heRef = startRef;
        do {
            if ( targetRef->testPointInside(heRef->getStartingVertex()->getPosition(),
                     numericContext.bigEpsilon()) != Geometry::OUTSIDE ) {
                appendUniquePoint(points, heRef->getStartingVertex()->getPosition());
            }
            heRef = heRef->next();
        } while ( heRef != 0 && heRef != startRef );
    }
}

void Classifier::appendBoundaryIntersections(
    Polygon& points,
    _PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef)
{
    long int i;
    long int j;
    int dominantCoordinate = dominantCoordinateForFace(faceARef);

    for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopARef = faceARef->getBoundariesList().get(i);
        if ( loopARef == 0 ) {
            continue;
        }
        for ( j = 0; j < faceBRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopBRef = faceBRef->getBoundariesList().get(j);
            if ( loopBRef != 0 ) {
                appendLoopIntersections(points, loopARef, loopBRef,
                    dominantCoordinate);
            }
        }
    }
}

void Classifier::appendLoopIntersections(
    Polygon& points,
    _PolyhedralBoundedSolidLoop* loopARef,
    _PolyhedralBoundedSolidLoop* loopBRef,
    int dominantCoordinate)
{
    long int i;
    long int j;

    for ( i = 0; i < loopARef->getHalfEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(i);
        if ( heARef == 0 || heARef->next() == 0 ) {
            continue;
        }
        for ( j = 0; j < loopBRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(j);
            if ( heBRef == 0 || heBRef->next() == 0 ) {
                continue;
            }
            appendSegmentIntersection(points, heARef, heBRef, dominantCoordinate);
        }
    }
}

void Classifier::appendSegmentIntersection(
    Polygon& points,
    _PolyhedralBoundedSolidHalfEdge* heARef,
    _PolyhedralBoundedSolidHalfEdge* heBRef,
    int dominantCoordinate)
{
    Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(),
        dominantCoordinate);
    Vector2Dd a2 = projectPointTo2D(heARef->next()->getStartingVertex()->getPosition(),
        dominantCoordinate);
    Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(),
        dominantCoordinate);
    Vector2Dd b2 = projectPointTo2D(heBRef->next()->getStartingVertex()->getPosition(),
        dominantCoordinate);
    double den;
    double t;

    if ( !segmentsCrossProperly2D(a1, a2, b1, b2) ) {
        return;
    }

    Vector2Dd da(a2.x() - a1.x(), a2.y() - a1.y());
    Vector2Dd db(b2.x() - b1.x(), b2.y() - b1.y());
    Vector2Dd ba(b1.x() - a1.x(), b1.y() - a1.y());
    den = cross2D(da, db);
    if ( std::fabs(den) <= numericContext.bigEpsilon() ) {
        return;
    }

    t = cross2D(ba, db) / den;
    appendUniquePoint(points, heARef->getStartingVertex()->getPosition().add(
        heARef->next()->getStartingVertex()->getPosition()
            .subtract(heARef->getStartingVertex()->getPosition()).multiply(t)));
}

double Classifier::cross2D(const Vector2Dd& a, const Vector2Dd& b)
{
    return a.x()*b.y() - a.y()*b.x();
}

void Classifier::appendUniquePoint(Polygon& points, const Vector3Dd& point)
{
    size_t i;

    for ( i = 0; i < static_cast<size_t>(points.size()); i++ ) {
        if ( PolyhedralBoundedSolidNumericPolicy::pointsCoincident(
                points.get(i), point, numericContext) ) {
            return;
        }
    }
    points.add(point);
}

void Classifier::sortCoplanarPolygon(Polygon& points, const Vector3Dd& normal)
{
    Vector3Dd center;
    Vector3Dd u;
    Vector3Dd v;
    Vector3Dd n;
    size_t i;

    if ( points.size() < 3 ) {
        return;
    }

    for ( i = 0; i < static_cast<size_t>(points.size()); i++ ) {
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
    points.sort([&center, &u, &v](const Vector3Dd& p1, const Vector3Dd& p2) {
            Vector3Dd d1 = p1.subtract(center);
            Vector3Dd d2 = p2.subtract(center);
            double a1 = std::atan2(d1.dotProduct(v), d1.dotProduct(u));
            double a2 = std::atan2(d2.dotProduct(v), d2.dotProduct(u));
            return java::Double::compare(a1, a2) < 0;
        });
}

double Classifier::coplanarPolygonAreaMagnitude(const Polygon& points,
    const Vector3Dd& normal)
{
    Vector3Dd accumulator;
    size_t i;

    if ( points.size() < 3 ) {
        return 0.0;
    }

    for ( i = 0; i < static_cast<size_t>(points.size()); i++ ) {
        const Vector3Dd& p = points.get(i);
        const Vector3Dd& q = points.get((i+1)%points.size());
        accumulator = accumulator.add(p.crossProduct(q));
    }

    return std::fabs(accumulator.dotProduct(normal.normalized())) * 0.5;
}

double Classifier::polygonArea(const Polygon& points)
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
    return 0.5 * java::Math::sqrt(nx * nx + ny * ny + nz * nz);
}

PolyhedralBoundedSolid* Classifier::createLaminaFromPolygon(
    const Polygon& points)
{
    /// OWN: handed to `parentSolidRef`, returned to the caller.
    PolyhedralBoundedSolid* solid;
    size_t i;

    solid = new PolyhedralBoundedSolid();
    if ( points.size() < 3 ) {
        return solid;
    }

    PolyhedralBoundedSolidEulerOperators::mvfs(solid, points.get(0), 1, 1);
    for ( i = 1; i < static_cast<size_t>(points.size()); i++ ) {
        PolyhedralBoundedSolidEulerOperators::smev(solid, 1, (int)i,
            (int)i + 1, points.get(i));
    }
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, (int)points.size(),
        1, 2);
    return solid;
}

bool Classifier::faceHasInteriorVertexOrEdgeMidpoint(
    _PolyhedralBoundedSolidFace* sourceRef,
    _PolyhedralBoundedSolidFace* targetRef)
{
    long int i;

    for ( i = 0; i < sourceRef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopRef = sourceRef->getBoundariesList().get(i);
        /// BORROW: result of `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* startRef;
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge::next`; valid in this
        /// function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heRef;

        if ( loopRef == 0 || loopRef->getBoundaryStartHalfEdge() == 0 ) {
            continue;
        }
        startRef = loopRef->getBoundaryStartHalfEdge();
        heRef = startRef;
        do {
            if ( targetRef->testPointInside(heRef->getStartingVertex()->getPosition(),
                     numericContext.bigEpsilon()) == Geometry::INSIDE ) {
                return true;
            }
            if ( heRef->next() != 0 ) {
                Vector3Dd midpoint = heRef->getStartingVertex()->getPosition().add(
                    heRef->next()->getStartingVertex()->getPosition()
                        .subtract(heRef->getStartingVertex()->getPosition())
                        .multiply(0.5));
                if ( targetRef->testPointInside(midpoint,
                         numericContext.bigEpsilon()) == Geometry::INSIDE ) {
                    return true;
                }
            }
            heRef = heRef->next();
        } while ( heRef != 0 && heRef != startRef );
    }

    return false;
}

bool Classifier::faceBoundariesCrossProperly(
    _PolyhedralBoundedSolidFace* faceARef,
    _PolyhedralBoundedSolidFace* faceBRef)
{
    long int i;
    long int j;
    int dominantCoordinate = dominantCoordinateForFace(faceARef);

    for ( i = 0; i < faceARef->getBoundariesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidLoop* loopARef = faceARef->getBoundariesList().get(i);
        if ( loopARef == 0 ) {
            continue;
        }
        for ( j = 0; j < faceBRef->getBoundariesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidLoop* loopBRef = faceBRef->getBoundariesList().get(j);
            if ( loopBRef != 0 &&
                 loopsCrossProperly(loopARef, loopBRef, dominantCoordinate) ) {
                return true;
            }
        }
    }

    return false;
}

bool Classifier::loopsCrossProperly(_PolyhedralBoundedSolidLoop* loopARef,
    _PolyhedralBoundedSolidLoop* loopBRef,
    int dominantCoordinate)
{
    long int i;
    long int j;

    for ( i = 0; i < loopARef->getHalfEdgesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidHalfEdge* heARef = loopARef->getHalfEdgesList().get(i);
        if ( heARef == 0 || heARef->next() == 0 ) {
            continue;
        }
        Vector2Dd a1 = projectPointTo2D(heARef->getStartingVertex()->getPosition(),
            dominantCoordinate);
        Vector2Dd a2 = projectPointTo2D(heARef->next()->getStartingVertex()->getPosition(),
            dominantCoordinate);

        for ( j = 0; j < loopBRef->getHalfEdgesList().size(); j++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidHalfEdge* heBRef = loopBRef->getHalfEdgesList().get(j);
            if ( heBRef == 0 || heBRef->next() == 0 ) {
                continue;
            }
            Vector2Dd b1 = projectPointTo2D(heBRef->getStartingVertex()->getPosition(),
                dominantCoordinate);
            Vector2Dd b2 = projectPointTo2D(
                heBRef->next()->getStartingVertex()->getPosition(), dominantCoordinate);
            if ( segmentsCrossProperly2D(a1, a2, b1, b2) ) {
                return true;
            }
        }
    }

    return false;
}

int Classifier::dominantCoordinateForFace(_PolyhedralBoundedSolidFace* faceRef)
{
    /// OWN: deleted in this function.
    InfinitePlane* plane = faceRef->getContainingPlane();
    Vector3Dd n = plane->getNormal();
    delete plane;

    if ( std::fabs(n.x()) >= std::fabs(n.y()) &&
         std::fabs(n.x()) >= std::fabs(n.z()) ) {
        return 1;
    }
    if ( std::fabs(n.y()) >= std::fabs(n.x()) &&
         std::fabs(n.y()) >= std::fabs(n.z()) ) {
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
    return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
}

bool Classifier::segmentsCrossProperly2D(const Vector2Dd& a1,
    const Vector2Dd& a2, const Vector2Dd& b1, const Vector2Dd& b2)
{
    double o1 = orientation2D(a1, a2, b1);
    double o2 = orientation2D(a1, a2, b2);
    double o3 = orientation2D(b1, b2, a1);
    double o4 = orientation2D(b1, b2, a2);
    double tolerance = PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(a1, a2, b1, numericContext);

    tolerance = java::Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(a1, a2, b2, numericContext));
    tolerance = java::Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(b1, b2, a1, numericContext));
    tolerance = java::Math::max(tolerance, PolyhedralBoundedSolidNumericPolicy
        ::orientationTolerance2D(b1, b2, a2, numericContext));

    return ((o1 > tolerance && o2 < -tolerance) ||
            (o1 < -tolerance && o2 > tolerance)) &&
           ((o3 > tolerance && o4 < -tolerance) ||
            (o3 < -tolerance && o4 > tolerance));
}
