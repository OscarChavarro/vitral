//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetIntersector Intersector;

namespace {

typedef java::ArrayList<PolyhedralBoundedSolidFaceGeometry*> Faces;

/** Distance, in tolerances, under which two elements touch. */
const double REACH_IN_TOLERANCES = 2.0;

}

_PolyhedralBoundedSolidSetIntersector::
    _PolyhedralBoundedSolidSetIntersector(PolyhedralBoundedSolid* aRef,
    PolyhedralBoundedSolid* bRef, double reach)
    : reachDistance(reach)
{
    solidsRef[A] = aRef;
    solidsRef[B] = bRef;
}

double Intersector::reach(double factor)
{
    return factor * REACH_IN_TOLERANCES * numericContext.bigEpsilon();
}

Intersector::GenerationResult Intersector::setOpGenerate(
    PolyhedralBoundedSolid* inSolidARef, PolyhedralBoundedSolid* inSolidBRef,
    double reachFactor)
{
    _PolyhedralBoundedSolidSetIntersector intersector(inSolidARef, inSolidBRef,
        reach(reachFactor));

    intersector.selectElements();
    intersector.joinVerticesWithVertices();
    intersector.joinVerticesWithEdges(A);
    intersector.joinVerticesWithEdges(B);
    intersector.joinEdgesWithEdges();
    intersector.joinVerticesWithFaces(A);
    intersector.joinVerticesWithFaces(B);
    intersector.joinEdgesWithFaces(A);
    intersector.joinEdgesWithFaces(B);
    return intersector.result;
}

//= Elements ===============================================================

void Intersector::selectElements()
{
    Vector3Dd boxes[2][2];
    int k;
    int i;

    box(solidsRef[A], boxes[A]);
    box(solidsRef[B], boxes[B]);
    for ( k = 0; k < 2; k++ ) {
        /// BORROW: element of `boxes`; valid in this function; never deleted here.
        Vector3Dd* boxRef = boxes[1 - k];

        for ( i = 0; i < solidsRef[k]->getVerticesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidVertex* vRef =
                solidsRef[k]->getVerticesList().get(i);
            if ( boxesTouch(vRef->getPosition(), vRef->getPosition(), boxRef[0], boxRef[1]) ) {
                vertices[k].add(vRef);
            }
        }
        for ( i = 0; i < solidsRef[k]->getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted
            /// here.
            _PolyhedralBoundedSolidEdge* eRef =
                solidsRef[k]->getEdgesList().get(i);
            if ( boxesTouch(start(eRef)->getPosition(), end(eRef)->getPosition(), boxRef[0],
                     boxRef[1]) ) {
                edges[k].add(eRef);
            }
        }
    }
}

void Intersector::box(PolyhedralBoundedSolid* solidRef, Vector3Dd cornersRef[2])
{
    /// OWN: deleted in this function.
    double* minMax = solidRef->getMinMax();

    cornersRef[0] = Vector3Dd(minMax[0], minMax[1], minMax[2]);
    cornersRef[1] = Vector3Dd(minMax[3], minMax[4], minMax[5]);
    delete[] minMax;
}

_PolyhedralBoundedSolidVertex* Intersector::start(
    _PolyhedralBoundedSolidEdge* eRef)
{
    return eRef->getRightHalf()->getStartingVertex();
}

_PolyhedralBoundedSolidVertex* Intersector::end(_PolyhedralBoundedSolidEdge* eRef)
{
    return eRef->getLeftHalf()->getStartingVertex();
}

/** Each box is given by two opposite corners, in any order. */
bool Intersector::boxesTouch(const Vector3Dd& a, const Vector3Dd& b,
    const Vector3Dd& c, const Vector3Dd& d)
{
    return intervalsTouch(a.x(), b.x(), c.x(), d.x()) &&
        intervalsTouch(a.y(), b.y(), c.y(), d.y()) &&
        intervalsTouch(a.z(), b.z(), c.z(), d.z());
}

/** The margin covers the positions that the joins change. */
bool Intersector::intervalsTouch(double a, double b, double c, double d)
{
    double margin = 4.0 * reachDistance;

    return java::Math::max(a, b) + margin >= java::Math::min(c, d) &&
        java::Math::max(c, d) + margin >= java::Math::min(a, b);
}

//= Contacts ===============================================================

_PolyhedralBoundedSolidVertex* Intersector::vertexContactOf(
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex** foundRef = vertexContacts.get(vRef);

    return foundRef == nullptr ? nullptr : *foundRef;
}

_PolyhedralBoundedSolidFace* Intersector::faceContactOf(
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace** foundRef = faceContacts.get(vRef);

    return foundRef == nullptr ? nullptr : *foundRef;
}

bool Intersector::isFree(_PolyhedralBoundedSolidVertex* vRef)
{
    return !vertexContacts.containsKey(vRef) && !faceContacts.containsKey(vRef);
}

/** True when generate found the vertex in contact with the face. */
bool Intersector::touches(_PolyhedralBoundedSolidVertex* vRef,
    _PolyhedralBoundedSolidFace* faceRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidSetIntersector::vertexContactOf`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* otherRef = vertexContactOf(vRef);

    if ( otherRef == nullptr ) {
        return faceContactOf(vRef) == faceRef;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* heRef = otherRef->getEmanatingHalfEdge();
    do {
        if ( heRef->getParentLoop()->getParentFace() == faceRef ) {
            return true;
        }
        heRef = heRef->mirrorHalfEdge()->next();
    } while ( heRef != otherRef->getEmanatingHalfEdge() );
    return false;
}

/** Puts the vertex of `solid` at the position of the other one. */
void Intersector::join(int solid, _PolyhedralBoundedSolidVertex* vRef,
    _PolyhedralBoundedSolidVertex* otherRef)
{
    _PolyhedralBoundedSolidSetOperatorVertexVertex contact;

    contact.setVa(solid == A ? vRef : otherRef);
    contact.setVb(solid == A ? otherRef : vRef);
    vRef->setPosition(otherRef->getPosition());
    vertexContacts.put(vRef, otherRef);
    vertexContacts.put(otherRef, vRef);
    result.sonvv().add(contact);
}

void Intersector::join(int solid, _PolyhedralBoundedSolidVertex* vRef,
    _PolyhedralBoundedSolidFace* faceRef)
{
    _PolyhedralBoundedSolidSetOperatorVertexFace contact;

    contact.setV(vRef);
    contact.setF(faceRef);
    faceContacts.put(vRef, faceRef);
    (solid == A ? result.sonva() : result.sonvb()).add(contact);
}

/** Divides the edge; the part after `position` is a new edge. */
_PolyhedralBoundedSolidVertex* Intersector::divide(int solid,
    _PolyhedralBoundedSolidEdge* eRef, const Vector3Dd& position)
{
    int id = idNamespaceRef != nullptr ?
        idNamespaceRef->nextVertexId(solidsRef[solid], solidsRef[1 - solid]) :
        java::Math::max(solidsRef[A]->getMaxVertexId(), solidsRef[B]->getMaxVertexId()) +
            1;

    PolyhedralBoundedSolidEulerOperators::lmev(solidsRef[solid], eRef->getRightHalf(),
        eRef->getLeftHalf()->next(), id, position);
    edges[solid].add(eRef->getRightHalf()->previous()->getParentEdge());
    return eRef->getRightHalf()->getStartingVertex();
}

//= Vertices ===============================================================

void Intersector::joinVerticesWithVertices()
{
    int i;
    int j;

    for ( i = 0; i < vertices[B].size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = vertices[B].get(i);
        /// BORROW: `otherRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* nearestRef = nullptr;
        double best = reachDistance;
        for ( j = 0; j < vertices[A].size(); j++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            _PolyhedralBoundedSolidVertex* otherRef = vertices[A].get(j);
            if ( !boxesTouch(vRef->getPosition(), vRef->getPosition(), otherRef->getPosition(),
                     otherRef->getPosition()) || !isFree(otherRef) ) {
                continue;
            }
            double distance = vRef->getPosition().subtract(otherRef->getPosition())
                .length();
            if ( distance <= best ) {
                best = distance;
                nearestRef = otherRef;
            }
        }
        if ( nearestRef != nullptr ) {
            join(B, vRef, nearestRef);
        }
    }
}

void Intersector::joinVerticesWithEdges(int solid)
{
    java::ArrayList<_PolyhedralBoundedSolidEdge*>& others = edges[1 - solid];
    int i;
    int j;

    for ( i = 0; i < vertices[solid].size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = vertices[solid].get(i);
        /// BORROW: `eRef`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* nearestRef = nullptr;
        double best = reachDistance;
        if ( !isFree(vRef) ) {
            continue;
        }
        for ( j = 0; j < others.size(); j++ ) {
            /// BORROW: element of `others`; valid in this function; never deleted here.
            _PolyhedralBoundedSolidEdge* eRef = others.get(j);
            Vector3Dd p = start(eRef)->getPosition();
            Vector3Dd q = end(eRef)->getPosition();
            if ( !boxesTouch(vRef->getPosition(), vRef->getPosition(), p, q) ) {
                continue;
            }
            Vector3Dd along = q.subtract(p);
            double t = vRef->getPosition().subtract(p).dotProduct(along) /
                along.dotProduct(along);
            if ( !(t > 0.0 && t < 1.0) ) {
                continue;
            }
            double distance = p.add(along.multiply(t)).subtract(
                vRef->getPosition()).length();
            if ( distance <= best ) {
                best = distance;
                nearestRef = eRef;
            }
        }
        if ( nearestRef != nullptr ) {
            join(solid, vRef, divide(1 - solid, nearestRef, vRef->getPosition()));
        }
    }
}

void Intersector::joinVerticesWithFaces(int solid)
{
    /// BORROW: element of `solidsRef`; valid in this function; never deleted here.
    PolyhedralBoundedSolid* otherRef = solidsRef[1 - solid];
    Faces faces = PolyhedralBoundedSolidFaceGeometry::of(otherRef);
    int i;
    int j;

    for ( i = 0; i < vertices[solid].size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vRef = vertices[solid].get(i);
        int nearest = -1;
        double best = reachDistance;
        if ( !isFree(vRef) ) {
            continue;
        }
        for ( j = 0; j < faces.size(); j++ ) {
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
            /// function; never deleted here.
            InfinitePlane* planeRef = faces.get(j)->getPlane();
            if ( planeRef == nullptr ||
                 std::fabs(planeRef->pointDistance(vRef->getPosition())) > best ||
                 !isInside(otherRef->getPolygonsList().get(j), faces.get(j),
                     planeRef->projectPoint(vRef->getPosition())) ) {
                continue;
            }
            best = std::fabs(planeRef->pointDistance(vRef->getPosition()));
            nearest = j;
        }
        if ( nearest >= 0 ) {
            vRef->setPosition(faces.get(nearest)->getPlane()->projectPoint(
                vRef->getPosition()));
            join(solid, vRef, otherRef->getPolygonsList().get(nearest));
        }
    }
    PolyhedralBoundedSolidFaceGeometry::release(faces);
}

bool Intersector::isInside(_PolyhedralBoundedSolidFace* faceRef,
    PolyhedralBoundedSolidFaceGeometry* geometryRef, const Vector3Dd& point)
{
    return !geometryRef->projectionExcludes(point,
            numericContext.epsilon()) &&
        faceRef->testPointInside(point, numericContext.epsilon(),
            geometryRef->getPlane()) != Geometry::OUTSIDE;
}

//= Edges ==================================================================

void Intersector::joinEdgesWithEdges()
{
    int i;
    int j;

    for ( i = 0; i < edges[A].size(); i++ ) {
        for ( j = 0; j < edges[B].size(); j++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            _PolyhedralBoundedSolidEdge* aRef = edges[A].get(i);
            /// BORROW: element of a list; valid in this function; never deleted here.
            _PolyhedralBoundedSolidEdge* bRef = edges[B].get(j);
            if ( boxesTouch(start(aRef)->getPosition(), end(aRef)->getPosition(),
                     start(bRef)->getPosition(), end(bRef)->getPosition()) ) {
                joinEdges(aRef, bRef);
            }
        }
    }
}

void Intersector::joinEdges(_PolyhedralBoundedSolidEdge* aRef,
    _PolyhedralBoundedSolidEdge* bRef)
{
    if ( shareContact(aRef, bRef) ) {
        return;
    }
    Vector3Dd p = start(aRef)->getPosition();
    Vector3Dd q = start(bRef)->getPosition();
    Vector3Dd alongA = end(aRef)->getPosition().subtract(p);
    Vector3Dd alongB = end(bRef)->getPosition().subtract(q);
    Vector3Dd normal = alongA.crossProduct(alongB);
    double area = normal.dotProduct(normal);

    if ( area <= 0.0 ) {
        return;
    }
    Vector3Dd between = q.subtract(p);
    double s = between.crossProduct(alongB).dotProduct(normal) / area;
    double t = between.crossProduct(alongA).dotProduct(normal) / area;
    if ( !(s > 0.0 && s < 1.0 && t > 0.0 && t < 1.0) ||
         std::fabs(between.dotProduct(normal)) > reachDistance *
             std::sqrt(area) ) {
        return;
    }
    Vector3Dd position = p.add(alongA.multiply(s)).add(
        q.add(alongB.multiply(t))).multiply(0.5);
    join(A, divide(A, aRef, position), divide(B, bRef, position));
}

bool Intersector::shareContact(_PolyhedralBoundedSolidEdge* aRef,
    _PolyhedralBoundedSolidEdge* bRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidSetIntersector::vertexContactOf`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* firstRef = vertexContactOf(start(aRef));
    /// BORROW: result of `_PolyhedralBoundedSolidSetIntersector::vertexContactOf`; valid in this
    /// function; never deleted here.
    _PolyhedralBoundedSolidVertex* secondRef = vertexContactOf(end(aRef));

    return (firstRef != nullptr && (firstRef == start(bRef) || firstRef == end(bRef))) ||
        (secondRef != nullptr && (secondRef == start(bRef) || secondRef == end(bRef)));
}

void Intersector::joinEdgesWithFaces(int solid)
{
    /// BORROW: element of `solidsRef`; valid in this function; never deleted here.
    PolyhedralBoundedSolid* otherRef = solidsRef[1 - solid];
    Faces faces = PolyhedralBoundedSolidFaceGeometry::of(otherRef);
    int i;
    int j;

    for ( i = 0; i < edges[solid].size(); i++ ) {
        /// BORROW: element of a list; valid in this function; never deleted here.
        _PolyhedralBoundedSolidEdge* eRef = edges[solid].get(i);
        for ( j = 0; j < faces.size(); j++ ) {
            if ( faces.get(j)->getPlane() != nullptr &&
                 !faces.get(j)->segmentSeparatedFrom(start(eRef)->getPosition(),
                     end(eRef)->getPosition(), reachDistance) ) {
                joinEdgeWithFace(solid, eRef,
                    otherRef->getPolygonsList().get(j), faces.get(j));
            }
        }
    }
    PolyhedralBoundedSolidFaceGeometry::release(faces);
}

void Intersector::joinEdgeWithFace(int solid, _PolyhedralBoundedSolidEdge* eRef,
    _PolyhedralBoundedSolidFace* faceRef,
    PolyhedralBoundedSolidFaceGeometry* geometryRef)
{
    Vector3Dd p = start(eRef)->getPosition();
    Vector3Dd q = end(eRef)->getPosition();
    double before = geometryRef->getPlane()->pointDistance(p);
    double after = geometryRef->getPlane()->pointDistance(q);

    if ( !((before < 0.0 && after > 0.0) || (before > 0.0 && after < 0.0)) ||
         touches(start(eRef), faceRef) || touches(end(eRef), faceRef) ) {
        return;
    }
    Vector3Dd position = p.add(q.subtract(p).multiply(
        before / (before - after)));
    if ( isInside(faceRef, geometryRef, position) ) {
        join(solid, divide(solid, eRef, position), faceRef);
    }
}
