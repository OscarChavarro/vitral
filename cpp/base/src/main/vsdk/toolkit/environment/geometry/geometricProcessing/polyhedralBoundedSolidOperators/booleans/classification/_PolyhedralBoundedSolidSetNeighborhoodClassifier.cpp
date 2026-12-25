//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <cfloat>
#include <cmath>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetNeighborhoodClassifier Classifier;

namespace {

const int A = _SetOperationCurveRay::A;
const int B = _SetOperationCurveRay::B;

const int OUT = 0;
const int IN = 1;
const int ON_SAME = 2;
const int ON_OPPOSITE = 3;

/** Sine under which two planes are told apart by their contacts. */
const double NEARLY_PARALLEL = 0.1;

/** Difference with a half turn under which a sector is straight. */
const double STRAIGHT = 1.0e-3;

}

Classifier::_Contact::_Contact()
    : faceRef(nullptr)
{
    int k;

    for ( k = 0; k < 2; k++ ) {
        side[k] = nullptr;
        vertexRef[k] = nullptr;
    }
}

Classifier::_Contact::~_Contact()
{
    delete side[A];
    delete side[B];
}

void Classifier::_Contact::addCoplanarFaces(
    _PolyhedralBoundedSolidFace* faceOfARef, _PolyhedralBoundedSolidFace* faceOfBRef)
{
    coplanarOfA.add(faceOfARef);
    coplanarOfB.add(faceOfBRef);
}

void Classifier::_Contact::buildNeighborhoods(
    _SetOperationNeighborhood::FaceNormals& normals)
{
    int k;

    for ( k = 0; k < 2; k++ ) {
        side[k] = vertexRef[k] != nullptr ?
            new _SetOperationNeighborhood(vertexRef[k], normals) :
            new _SetOperationNeighborhood(faceRef, vertexRef[1 - k]->getPosition(),
                normals);
    }
}

_PolyhedralBoundedSolidSetNeighborhoodClassifier::
    _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
    PolyhedralBoundedSolid* solidARef, PolyhedralBoundedSolid* solidBRef,
    _SetOperationContext& ctx)
    : operation(op), ctx(ctx)
{
    solidsRef[A] = solidARef;
    solidsRef[B] = solidBRef;
}

_PolyhedralBoundedSolidSetNeighborhoodClassifier::
    ~_PolyhedralBoundedSolidSetNeighborhoodClassifier()
{
    int i;

    for ( i = 0; i < ownedContacts.size(); i++ ) {
        delete ownedContacts.get(i);
    }
}

_PolyhedralBoundedSolidVertex* Classifier::vertexContactOf(
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidVertex** foundRef = vertexContacts.get(vRef);

    return foundRef == nullptr ? nullptr : *foundRef;
}

_PolyhedralBoundedSolidFace* Classifier::faceContactOf(
    _PolyhedralBoundedSolidVertex* vRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidFace** foundRef = faceContacts.get(vRef);

    return foundRef == nullptr ? nullptr : *foundRef;
}

Classifier::_Contact* Classifier::contactAt(_PolyhedralBoundedSolidVertex* vRef)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    _Contact** foundRef = contactOf.get(vRef);

    return foundRef == nullptr ? nullptr : *foundRef;
}

Classifier::_Contact* Classifier::newContact()
{
    /// OWN: handed to list `ownedContacts`, returned to the caller.
    _Contact* contact = new _Contact();

    ownedContacts.add(contact);
    return contact;
}

void Classifier::classify(int op, PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef, _SetOperationContext& ctx)
{
    _PolyhedralBoundedSolidSetNeighborhoodClassifier classifier(op, solidARef,
        solidBRef, ctx);
    java::ArrayList<_Contact*> contacts = classifier.contacts();
    int i;

    // Every contact is classified before the first null edge goes in:
    // null edges change what the half-edges around a vertex reach.
    for ( i = 0; i < contacts.size(); i++ ) {
        classifier.findRays(contacts.get(i));
    }
    for ( i = 0; i < contacts.size(); i++ ) {
        classifier.insertNullEdges(contacts.get(i));
    }
}

java::ArrayList<Classifier::_Contact*> Classifier::contacts()
{
    java::ArrayList<_Contact*> contacts;
    int i;

    for ( i = 0; i < ctx.getSonvv().size(); i++ ) {
        _PolyhedralBoundedSolidSetOperatorVertexVertex found =
            ctx.getSonvv().get(i);
        if ( !isFree(found.getVa()) || !isFree(found.getVb()) ) {
            continue;
        }
        vertexContacts.put(found.getVa(), found.getVb());
        vertexContacts.put(found.getVb(), found.getVa());
        /// ARENA: contact of `ownedContacts`; deleted with the classifier.
        _Contact* contactRef = newContact();
        contactRef->vertexRef[A] = found.getVa();
        contactRef->vertexRef[B] = found.getVb();
        contacts.add(contactRef);
    }
    for ( i = 0; i < ctx.getSonva().size(); i++ ) {
        addVertexOnFace(ctx.getSonva().get(i), A, contacts);
    }
    for ( i = 0; i < ctx.getSonvb().size(); i++ ) {
        addVertexOnFace(ctx.getSonvb().get(i), B, contacts);
    }
    for ( i = 0; i < contacts.size(); i++ ) {
        /// BORROW: element of `contacts`; valid in this function; never deleted here.
        _Contact* contactRef = contacts.get(i);
        contactRef->buildNeighborhoods(faceNormals);
        contactOf.put(contactRef->vertexRef[A], contactRef);
        contactOf.put(contactRef->vertexRef[B], contactRef);
    }
    contactOf.remove(nullptr);
    for ( i = 0; i < contacts.size(); i++ ) {
        findCoplanarFaces(contacts.get(i));
    }
    return contacts;
}

/**
A vertex touches the other solid at one element. Inside the tolerance
band generate can report a second one, next to the first.
*/
bool Classifier::isFree(_PolyhedralBoundedSolidVertex* vRef)
{
    return !vertexContacts.containsKey(vRef) && !faceContacts.containsKey(vRef);
}

void Classifier::addVertexOnFace(
    _PolyhedralBoundedSolidSetOperatorVertexFace& found, int solidOfVertex,
    java::ArrayList<_Contact*>& contacts)
{
    if ( !isFree(found.getV()) ) {
        return;
    }
    faceContacts.put(found.getV(), found.getF());
    /// ARENA: contact of `ownedContacts`; deleted with the classifier.
    _Contact* contactRef = newContact();
    contactRef->vertexRef[solidOfVertex] = found.getV();
    contactRef->faceRef = found.getF();
    contacts.add(contactRef);
}

/** True when generate found the vertex in contact with the face. */
bool Classifier::touches(_PolyhedralBoundedSolidVertex* vRef,
    _PolyhedralBoundedSolidFace* faceRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier::vertexContactOf`; valid
    /// in this function; never deleted here.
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

//= Relative position of two sectors =======================================

/**
Finds the pairs of faces that lie on one plane where they overlap around
a contact. The overlap is a polygon, and the two faces are on one plane
there when all its corners are contacts. Away from it the faces can be
apart, when there is a small angle between them.
*/
void Classifier::findCoplanarFaces(_Contact* contactRef)
{
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* aRef = contactRef->side[A];
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* bRef = contactRef->side[B];
    int i;
    int j;
    int k;

    for ( i = 0; i < aRef->numberOfSectors(); i++ ) {
        for ( j = 0; j < bRef->numberOfSectors(); j++ ) {
            /// BORROW: result of `_SetOperationNeighborhood::faceOfSector`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidFace* faceOfARef = aRef->faceOfSector(i);
            /// BORROW: result of `_SetOperationNeighborhood::faceOfSector`; valid in this function;
            /// never deleted here.
            _PolyhedralBoundedSolidFace* faceOfBRef = bRef->faceOfSector(j);
            double sine = aRef->getNormals().get(i).crossProduct(bRef->getNormals().get(j))
                .length();
            if ( areCoplanar(contactRef, faceOfARef, faceOfBRef) ||
                 sine >= NEARLY_PARALLEL ) {
                continue;
            }
            if ( sine <= ctx.getReachFactor() *
                     numericContext.unitVectorTolerance() ) {
                contactRef->addCoplanarFaces(faceOfARef, faceOfBRef);
            }
            else if ( haveDifferentDirections(
                          sharedSpokes(contactRef, faceOfARef, faceOfBRef)) ) {
                java::ArrayList<_Contact*> corners = cornersOfOverlap(contactRef,
                    faceOfARef, faceOfBRef);
                for ( k = 0; k < corners.size(); k++ ) {
                    corners.get(k)->addCoplanarFaces(faceOfARef, faceOfBRef);
                }
            }
        }
    }
}

/**
Contacts around the overlap of two faces, from one of them. A contact
that is not followed by others in two directions means that the overlap
has a corner where the faces are apart.
@return an empty list (Java null) in that case
*/
java::ArrayList<Classifier::_Contact*> Classifier::cornersOfOverlap(_Contact* firstRef,
    _PolyhedralBoundedSolidFace* faceOfARef, _PolyhedralBoundedSolidFace* faceOfBRef)
{
    java::ArrayList<_Contact*> corners;
    int i;
    int j;

    corners.add(firstRef);
    for ( i = 0; i < corners.size(); i++ ) {
        java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> shared =
            sharedSpokes(corners.get(i), faceOfARef, faceOfBRef);
        /// BORROW: `nextRef`; valid in this function; never deleted here.
        _Contact* neighborRef = nullptr;
        bool hasTwo = false;
        for ( j = 0; j < shared.size(); j++ ) {
            /// BORROW: result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier::contactAt`;
            /// valid in this function; never deleted here.
            _Contact* nextRef = contactAt(
                shared.get(j)->next()->getStartingVertex());
            hasTwo = hasTwo || (neighborRef != nullptr && nextRef != neighborRef);
            neighborRef = nextRef;
            if ( !corners.contains(nextRef) ) {
                corners.add(nextRef);
            }
        }
        if ( !hasTwo ) {
            corners.clear();
            return corners;
        }
    }
    return corners;
}

bool Classifier::haveDifferentDirections(
    const java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& spokes)
{
    int i;
    int j;

    for ( i = 0; i < spokes.size(); i++ ) {
        for ( j = 0; j < i; j++ ) {
            Vector3Dd u = _SetOperationNeighborhood::vectorOf(
                spokes.get(i));
            Vector3Dd v = _SetOperationNeighborhood::vectorOf(
                spokes.get(j));
            if ( u.crossProduct(v).length() > 2.0 *
                     _PolyhedralBoundedSolidSetIntersector::reach(
                         ctx.getReachFactor()) *
                     java::Math::max(u.length(), v.length()) ) {
                return true;
            }
        }
    }
    return false;
}

/** Spokes of either face that go along both faces. */
java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> Classifier::sharedSpokes(
    _Contact* contactRef, _PolyhedralBoundedSolidFace* faceOfARef,
    _PolyhedralBoundedSolidFace* faceOfBRef)
{
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*> shared;

    addSharedSpokes(contactRef->side[A], faceOfARef, faceOfBRef, shared);
    addSharedSpokes(contactRef->side[B], faceOfBRef, faceOfARef, shared);
    return shared;
}

void Classifier::addSharedSpokes(_SetOperationNeighborhood* sideRef,
    _PolyhedralBoundedSolidFace* ownRef, _PolyhedralBoundedSolidFace* otherRef,
    java::ArrayList<_PolyhedralBoundedSolidHalfEdge*>& shared)
{
    int i;

    for ( i = 0; i < sideRef->getSpokes().size(); i++ ) {
        if ( (sideRef->faceOfSector(i) == ownRef ||
              sideRef->faceOfSector(sideRef->nextSector(i)) == ownRef) &&
             touches(sideRef->spokeEnd(i), otherRef) ) {
            shared.add(sideRef->getSpokes().get(i));
        }
    }
}

bool Classifier::areCoplanar(_Contact* contactRef,
    _PolyhedralBoundedSolidFace* faceOfARef, _PolyhedralBoundedSolidFace* faceOfBRef)
{
    int i;

    for ( i = 0; i < contactRef->coplanarOfA.size(); i++ ) {
        if ( contactRef->coplanarOfA.get(i) == faceOfARef &&
             contactRef->coplanarOfB.get(i) == faceOfBRef ) {
            return true;
        }
    }
    return false;
}

bool Classifier::areCoplanar(_Contact* contactRef, int solid, int sector,
    int otherSector)
{
    /// BORROW: result of `_SetOperationNeighborhood::faceOfSector`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidFace* ownRef =
        contactRef->side[solid]->faceOfSector(sector);
    /// BORROW: result of `_SetOperationNeighborhood::faceOfSector`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidFace* otherRef =
        contactRef->side[1 - solid]->faceOfSector(otherSector);

    return solid == A ? areCoplanar(contactRef, ownRef, otherRef) :
        areCoplanar(contactRef, otherRef, ownRef);
}

/**
Side of the plane of a sector on which a spoke of the other solid goes:
1 outwards, -1 inwards, 0 along it. What generate found in contact with
the face goes along it.
*/
int Classifier::sideOfSpoke(_SetOperationNeighborhood* ownRef, int spoke,
    _SetOperationNeighborhood* otherRef, int otherSector)
{
    if ( touches(ownRef->spokeEnd(spoke), otherRef->faceOfSector(otherSector)) ) {
        return 0;
    }
    double height = ownRef->getSpokeVectors().get(spoke).dotProduct(
        otherRef->getNormals().get(otherSector));

    return height > 0.0 ? 1 : (height < 0.0 ? -1 : 0);
}

//= Rays of the curve ======================================================

void Classifier::findRays(_Contact* contactRef)
{
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* aRef = contactRef->side[A];
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* bRef = contactRef->side[B];
    java::ArrayList<_SetOperationCurveRay*> meetings;
    int i;
    int j;

    for ( i = 0; i < aRef->getSpokes().size(); i++ ) {
        j = spokeAlong(aRef, i, bRef);
        if ( j >= 0 ) {
            meetings.add(meeting(contactRef, aRef->getSpokeVectors().get(i), i, true,
                j, true));
            continue;
        }
        j = sectorAlong(aRef, i, bRef);
        if ( j >= 0 ) {
            meetings.add(meeting(contactRef, aRef->getSpokeVectors().get(i), i, true,
                j, false));
        }
    }
    for ( j = 0; j < bRef->getSpokes().size(); j++ ) {
        if ( spokeAlong(bRef, j, aRef) < 0 ) {
            i = sectorAlong(bRef, j, aRef);
            if ( i >= 0 ) {
                meetings.add(meeting(contactRef, bRef->getSpokeVectors().get(j), i,
                    false, j, true));
            }
        }
    }
    for ( i = 0; i < aRef->numberOfSectors(); i++ ) {
        for ( j = 0; j < bRef->numberOfSectors(); j++ ) {
            addCrossing(contactRef, i, j, 1, meetings);
            addCrossing(contactRef, i, j, -1, meetings);
        }
    }

    for ( i = 0; i < meetings.size(); i++ ) {
        /// BORROW: element of `meetings`; valid in this function; never deleted here.
        _SetOperationCurveRay* rayRef = meetings.get(i);
        bool crossesA = rayRef->getInsideBefore()[A] != rayRef->getInsideAfter()[A];
        bool crossesB = rayRef->getInsideBefore()[B] != rayRef->getInsideAfter()[B];
        if ( crossesA != crossesB ) {
            throw SolidOperationFailedException(
                java::String("Boolean operation: the two solids disagree "
                    "about the intersection curve at ") +
                positionText(rayRef->getPosition()));
        }
        if ( crossesA ) {
            contactRef->around[A].add(rayRef);
            contactRef->around[B].add(rayRef);
        }
        else if ( isKept(A, rayRef->getInsideBefore()[A]) &&
                  isKept(B, rayRef->getInsideBefore()[B]) ) {
            throw touching(rayRef->getPosition(), "along an edge");
        }
    }
    sortAround(contactRef, A);
    sortAround(contactRef, B);
    if ( contactRef->around[A].isEmpty() ) {
        checkIsolatedContact(contactRef, meetings);
    }
    else {
        checkSingleNeighborhood(contactRef);
    }
}

/** Spoke of `otherRef` with the same two ends as that of `ownRef`, or -1. */
int Classifier::spokeAlong(_SetOperationNeighborhood* ownRef, int spoke,
    _SetOperationNeighborhood* otherRef)
{
    /// BORROW: result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier::vertexContactOf`; valid
    /// in this function; never deleted here.
    _PolyhedralBoundedSolidVertex* endRef =
        vertexContactOf(ownRef->spokeEnd(spoke));
    int i;

    for ( i = 0; endRef != nullptr && i < otherRef->getSpokes().size(); i++ ) {
        if ( otherRef->spokeEnd(i) == endRef ) {
            return i;
        }
    }
    return -1;
}

/**
Sector of `otherRef` that contains the spoke of `ownRef`, or -1. The spoke is
along none of the spokes of `otherRef`. Its end touches the face: generate
has divided the edges where they leave it.
*/
int Classifier::sectorAlong(_SetOperationNeighborhood* ownRef, int spoke,
    _SetOperationNeighborhood* otherRef)
{
    Vector3Dd vector = ownRef->getSpokeVectors().get(spoke);
    double best = DBL_MAX;
    int found = -1;
    int i;

    for ( i = 0; i < otherRef->numberOfSectors(); i++ ) {
        double distance = std::fabs(vector.dotProduct(
            otherRef->getNormals().get(i)));
        if ( distance < best &&
             touches(ownRef->spokeEnd(spoke), otherRef->faceOfSector(i)) &&
             otherRef->sectorContains(i, vector) ) {
            best = distance;
            found = i;
        }
    }
    return found;
}

_SetOperationCurveRay* Classifier::meeting(_Contact* contactRef,
    const Vector3Dd& vector, int placeA, bool alongSpokeA, int placeB,
    bool alongSpokeB)
{
    /// ARENA: ray of `_SetOperationContext::ownedRays`; deleted with the context.
    _SetOperationCurveRay* rayRef = ctx.newRay(
        contactRef->side[A]->getPosition(), Vector3Dd(vector).normalized());
    int k;

    rayRef->getPlace()[A] = placeA;
    rayRef->getPlace()[B] = placeB;
    rayRef->getAlongSpoke()[A] = alongSpokeA;
    rayRef->getAlongSpoke()[B] = alongSpokeB;
    for ( k = 0; k < 2; k++ ) {
        if ( !rayRef->getAlongSpoke()[k] ) {
            rayRef->getAngle()[k] = contactRef->side[k]->angleInSector(rayRef->getPlace()[k],
                rayRef->getDirection());
            rayRef->getFace()[k] = contactRef->side[k]->faceOfSector(rayRef->getPlace()[k]);
        }
    }
    if ( alongSpokeA ) {
        nameEdge(rayRef, _SetOperationCurveRay::ALONG_EDGE_OF_A,
            contactRef->side[A]->getSpokes().get(placeA));
    }
    else if ( alongSpokeB ) {
        nameEdge(rayRef, _SetOperationCurveRay::ALONG_EDGE_OF_B,
            contactRef->side[B]->getSpokes().get(placeB));
    }
    else {
        rayRef->setSegmentKind(_SetOperationCurveRay::ACROSS_TWO_FACES);
        rayRef->setSegmentId1(rayRef->getFace()[A]->getId());
        rayRef->setSegmentId2(rayRef->getFace()[B]->getId());
    }
    if ( alongSpokeA || alongSpokeB ) {
        classifySides(contactRef, rayRef);
    }
    return rayRef;
}

void Classifier::nameEdge(_SetOperationCurveRay* rayRef, int kind,
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    int first = heRef->getStartingVertex()->getId();
    int second = heRef->next()->getStartingVertex()->getId();

    rayRef->setSegmentKind(kind);
    rayRef->setSegmentId1(java::Math::min(first, second));
    rayRef->setSegmentId2(java::Math::max(first, second));
}

/**
Adds the line of sector `i` of A and sector `j` of B, in one of its two
directions, when it goes through the inside of both. On each solid it
leaves the spokes of the sector on the two sides of the plane of the
other one, so only the sides are looked at.
*/
void Classifier::addCrossing(_Contact* contactRef, int i, int j, int sign,
    java::ArrayList<_SetOperationCurveRay*>& meetings)
{
    if ( areCoplanar(contactRef, A, i, j) ||
         !crosses(contactRef, A, i, j, sign) ||
         !crosses(contactRef, B, j, i, -sign) ) {
        return;
    }
    /// BORROW: result of `_PolyhedralBoundedSolidSetNeighborhoodClassifier::meeting`; valid in this
    /// function; never deleted here.
    _SetOperationCurveRay* rayRef = meeting(contactRef,
        contactRef->side[A]->getNormals().get(i).crossProduct(
            contactRef->side[B]->getNormals().get(j)).multiply(sign), i, false, j,
        false);
    rayRef->getInsideBefore()[A] = sign > 0;
    rayRef->getInsideAfter()[A] = sign < 0;
    rayRef->getInsideBefore()[B] = sign < 0;
    rayRef->getInsideAfter()[B] = sign > 0;
    meetings.add(rayRef);
}

/**
True when the sector of `solid` contains the direction `sign` times its
normal by the one of the sector of the other solid.
*/
bool Classifier::crosses(_Contact* contactRef, int solid, int sector,
    int otherSector, int sign)
{
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* ownRef = contactRef->side[solid];
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* otherRef = contactRef->side[1 - solid];

    if ( ownRef->getFace() != nullptr ) {
        return true;
    }
    bool afterOwnSpoke = sign * sideOfSpoke(ownRef, sector, otherRef,
        otherSector) > 0;
    bool beforePreviousSpoke = sign * sideOfSpoke(ownRef,
        ownRef->previousSpoke(sector), otherRef, otherSector) < 0;
    return ownRef->angleOfSector(sector) > M_PI + STRAIGHT ?
        afterOwnSpoke || beforePreviousSpoke :
        afterOwnSpoke && beforePreviousSpoke;
}

//= Section perpendicular to a ray =========================================

/**
Classifies the surface of both solids next to a ray along an edge. In
the section perpendicular to the ray the surface of each solid is two
half-planes, in walking order: the solid goes counterclockwise from the
second one to the first one. Only their order around the ray matters.
*/
void Classifier::classifySides(_Contact* contactRef, _SetOperationCurveRay* rayRef)
{
    Vector3Dd axis;
    double angle[2][2];
    int coplanarWith[2][2] = { { -1, -1 }, { -1, -1 } };
    int k;
    int h;
    int g;

    for ( k = 0; k < 2; k++ ) {
        for ( h = 0; h < 2; h++ ) {
            Vector3Dd plane = halfPlane(contactRef->side[k], rayRef, k, h);
            if ( k == 0 && h == 0 ) {
                axis = plane;
            }
            angle[k][h] = turn(axis, plane, rayRef->getDirection());
        }
    }
    for ( h = 0; h < 2; h++ ) {
        for ( g = 0; g < 2; g++ ) {
            int i = sectorOf(contactRef->side[A], rayRef, A, h);
            int j = sectorOf(contactRef->side[B], rayRef, B, g);
            bool isSame = contactRef->side[A]->getNormals().get(i).dotProduct(
                contactRef->side[B]->getNormals().get(j)) > 0.0;
            double difference = wrapped(angle[A][h] - angle[B][g]);
            if ( std::fabs(difference) > NEARLY_PARALLEL ) {
                continue;
            }
            if ( areCoplanar(contactRef, A, i, j) ) {
                angle[A][h] = angle[B][g];
                coplanarWith[A][h] = isSame ? ON_SAME : ON_OPPOSITE;
                coplanarWith[B][g] = coplanarWith[A][h];
                continue;
            }
            // Outwards of B is counterclockwise of its first half-plane
            // and clockwise of the second one
            int side = sideOfHalfPlane(contactRef, rayRef, h, i, j);
            if ( (g == 0 ? side : -side) * difference < 0.0 ) {
                angle[A][h] = angle[B][g] - difference;
            }
        }
    }
    for ( k = 0; k < 2; k++ ) {
        rayRef->getInsideBefore()[k] = countsAsInside(k, stateOf(angle,
            coplanarWith, k, 0), operation);
        rayRef->getInsideAfter()[k] = countsAsInside(k, stateOf(angle,
            coplanarWith, k, 1), operation);
    }
}

int Classifier::stateOf(const double angleRef[2][2], const int coplanarWithRef[2][2],
    int solid, int which)
{
    /// BORROW: element of `angleRef`; valid in this function; never deleted here.
    const double* otherRef = angleRef[1 - solid];

    if ( coplanarWithRef[solid][which] >= 0 ) {
        return coplanarWithRef[solid][which];
    }
    return positive(angleRef[solid][which] - otherRef[1]) <
        positive(otherRef[0] - otherRef[1]) ? IN : OUT;
}

int Classifier::sectorOf(_SetOperationNeighborhood* sideRef,
    _SetOperationCurveRay* rayRef, int solid, int which)
{
    return which == 1 && rayRef->getAlongSpoke()[solid] ?
        sideRef->nextSector(rayRef->getPlace()[solid]) : rayRef->getPlace()[solid];
}

Vector3Dd Classifier::halfPlane(_SetOperationNeighborhood* sideRef,
    _SetOperationCurveRay* rayRef, int solid, int which)
{
    Vector3Dd normal = sideRef->getNormals().get(sectorOf(sideRef, rayRef, solid,
        which));

    return (which == 0 ? normal.crossProduct(rayRef->getDirection()) :
        rayRef->getDirection().crossProduct(normal)).normalized();
}

/**
Side of the plane of sector `j` of B on which half-plane `which` of A
lies, taken from the other spoke of its sector `i`; 0 when that spoke
does not tell.
*/
int Classifier::sideOfHalfPlane(_Contact* contactRef, _SetOperationCurveRay* rayRef,
    int which, int i, int j)
{
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* aRef = contactRef->side[A];

    if ( !rayRef->getAlongSpoke()[A] ) {
        return 0;
    }
    double angle = aRef->angleOfSector(i);
    if ( std::fabs(angle - M_PI) < STRAIGHT ) {
        return 0;
    }
    int side = sideOfSpoke(aRef, which == 0 ? aRef->previousSpoke(i) : i,
        contactRef->side[B], j);
    return angle < M_PI ? side : -side;
}

double Classifier::positive(double angle)
{
    return angle < 0.0 ? angle + 2.0 * M_PI : angle;
}

double Classifier::wrapped(double angle)
{
    if ( angle > M_PI ) {
        return angle - 2.0 * M_PI;
    }
    return angle <= -M_PI ? angle + 2.0 * M_PI : angle;
}

/** Counterclockwise angle about `axis` between two directions. */
double Classifier::turn(const Vector3Dd& from, const Vector3Dd& to,
    const Vector3Dd& axis)
{
    return positive(std::atan2(axis.crossProduct(from).dotProduct(to),
        from.dotProduct(to)));
}

bool Classifier::countsAsInside(int solid, int state, int op)
{
    if ( state == IN || state == OUT ) {
        return state == IN;
    }
    if ( op == UNION ) {
        return solid == B || state == ON_OPPOSITE;
    }
    return solid == A && state == ON_SAME;
}

bool Classifier::sharedSurfaceCountsAsInside(int solid, bool sameOrientation,
    int op)
{
    return countsAsInside(solid, sameOrientation ? ON_SAME : ON_OPPOSITE,
        op);
}

bool Classifier::isKept(int solid, bool inside, int op)
{
    return inside == (solid == A ? op == INTERSECTION : op != UNION);
}

bool Classifier::isKept(int solid, bool inside)
{
    return isKept(solid, inside, operation);
}

//= Order of the rays around each neighborhood =============================

bool Classifier::comesBefore(_SetOperationCurveRay* firstRef,
    _SetOperationCurveRay* secondRef, int solid)
{
    if ( firstRef->getPlace()[solid] != secondRef->getPlace()[solid] ) {
        return firstRef->getPlace()[solid] < secondRef->getPlace()[solid];
    }
    if ( firstRef->getAlongSpoke()[solid] != secondRef->getAlongSpoke()[solid] ) {
        return secondRef->getAlongSpoke()[solid];
    }
    return firstRef->getAngle()[solid] > secondRef->getAngle()[solid];
}

void Classifier::sortAround(_Contact* contactRef, int solid)
{
    java::ArrayList<_SetOperationCurveRay*>& rays = contactRef->around[solid];
    int n = rays.size();
    int i;
    int j;

    for ( i = 1; i < n; i++ ) {
        /// BORROW: element of `rays`; valid in this function; never deleted here.
        _SetOperationCurveRay* rayRef = rays.get(i);
        for ( j = i; j > 0 && comesBefore(rayRef, rays.get(j - 1), solid);
              j-- ) {
            rays.set(j, rays.get(j - 1));
        }
        rays.set(j, rayRef);
    }
    for ( i = 0; i < n; i++ ) {
        if ( rays.get(i)->getInsideAfter()[solid] !=
             rays.get((i + 1) % n)->getInsideBefore()[solid] ) {
            throw SolidOperationFailedException(
                java::String("Boolean operation: inconsistent sides around "
                    "the contact point ") +
                positionText(rays.get(i)->getPosition()) + " of solid " +
                (solid == A ? "A" : "B"));
        }
    }
}

//= Contacts that make the result non-manifold =============================

NonManifoldBooleanResultException Classifier::touching(const Vector3Dd& point,
    const char* howRef)
{
    return NonManifoldBooleanResultException(
        java::String("The parts of the two solids that make the result "
            "touch only ") +
        howRef + " at " + positionText(point) + ": the result is non-manifold; rejected");
}

/**
A contact that the curve does not pass through. The whole neighborhood
of each solid is on one side; when the result takes both, it has two
sheets of surface at the point.
*/
void Classifier::checkIsolatedContact(_Contact* contactRef,
    java::ArrayList<_SetOperationCurveRay*>& meetings)
{
    bool insideA;
    bool insideB;

    if ( !meetings.isEmpty() ) {
        // Kept on both sides has been rejected for each meeting
        return;
    }
    insideA = contactRef->side[B]->pointsInside(
        contactRef->side[A]->directionInSector(0, 0.5));
    insideB = contactRef->side[A]->pointsInside(
        contactRef->side[B]->directionInSector(0, 0.5));
    if ( isKept(A, insideA) && isKept(B, insideB) ) {
        throw touching(contactRef->side[A]->getPosition(), "at a point");
    }
}

/**
The sectors that the result takes from both solids are linked by the
rays. They must make one neighborhood: with more than one, sheets of
surface that are not joined meet at the point.
*/
void Classifier::checkSingleNeighborhood(_Contact* contactRef)
{
    java::ArrayList<_SetOperationCurveRay*>& aroundA = contactRef->around[A];
    /// BORROW: element of `aroundA`; valid in this function; never deleted here.
    _SetOperationCurveRay* startRef = aroundA.get(0);
    /// BORROW: `startRef`, result of
    /// `_PolyhedralBoundedSolidSetNeighborhoodClassifier::acrossKept`; valid in this function;
    /// never deleted here.
    _SetOperationCurveRay* rayRef = startRef;
    int steps = 0;

    do {
        rayRef = acrossKept(contactRef, rayRef, A);
        rayRef = acrossKept(contactRef, rayRef, B);
        steps += 2;
    } while ( rayRef != startRef && steps <= aroundA.size() );
    if ( steps != aroundA.size() ) {
        throw touching(startRef->getPosition(), "at a point");
    }
}

/** The ray at the other end of the kept sectors next to `rayRef`. */
_SetOperationCurveRay* Classifier::acrossKept(_Contact* contactRef,
    _SetOperationCurveRay* rayRef, int solid)
{
    java::ArrayList<_SetOperationCurveRay*>& rays = contactRef->around[solid];
    int i = rays.indexOf(rayRef);
    int n = rays.size();

    return isKept(solid, rayRef->getInsideAfter()[solid]) ?
        rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
}

//= Null edges =============================================================

void Classifier::insertNullEdges(_Contact* contactRef)
{
    java::ArrayList<_SetOperationCurveRay*>& aroundA = contactRef->around[A];
    java::ArrayList<_SetOperationCurveRay*>& aroundB = contactRef->around[B];
    java::ArrayList<_Token> tokens[2];
    /// ARENA: vertex of the solid's `verticesList`; deleted with the solid.
    _PolyhedralBoundedSolidVertex* centerRef[2];
    int k;

    if ( aroundA.isEmpty() ) {
        return;
    }
    for ( k = 0; k < 2; k++ ) {
        tokens[k] = tokensAround(contactRef, k);
        centerRef[k] = contactRef->vertexRef[k] != nullptr ? contactRef->vertexRef[k] :
            pointInsideFace(k, contactRef->side[k], tokens[k]);
    }
    while ( !aroundA.isEmpty() ) {
        int pair[2];

        findPair(aroundA, aroundB, pair);
        /// BORROW: element of `aroundA`; valid in this function; never deleted here.
        _SetOperationCurveRay* firstRef = aroundA.get(pair[0]);
        /// BORROW: element of `aroundA`; valid in this function; never deleted here.
        _SetOperationCurveRay* secondRef =
            aroundA.get((pair[0] + 1) % aroundA.size());
        /// BORROW: `firstRef`, `secondRef`; valid in this function; never deleted here.
        _SetOperationCurveRay* firstBRef = pair[1] == 1 ? firstRef : secondRef;
        /// BORROW: `firstRef`, `secondRef`; valid in this function; never deleted here.
        _SetOperationCurveRay* secondBRef = pair[1] == 1 ? secondRef : firstRef;

        centerRef[A] = separate(A, tokens[A], firstRef, secondRef, centerRef[A]);
        centerRef[B] = separate(B, tokens[B], firstBRef, secondBRef, centerRef[B]);
        ctx.getSonea().add(firstRef->getEnd()[A]->getParentEdge());
        ctx.getSoneb().add(firstRef->getEnd()[B]->getParentEdge());
        ctx.getRays().add(firstRef);
        ctx.getRays().add(secondRef);
        aroundA.remove(firstRef);
        aroundA.remove(secondRef);
        aroundB.remove(firstRef);
        aroundB.remove(secondRef);
        ctx.getInsideByVertex().put(centerRef[A],
            firstRef->getInsideBefore()[A]);
        ctx.getInsideByVertex().put(centerRef[B],
            firstBRef->getInsideBefore()[B]);
    }
}

/**
Two rays next to each other around both neighborhoods, so that the part
between them can be separated on each solid without crossing the rest
of the curve.
@param foundRef index in `aroundA` of the first one, the second being the next;
        and 1 when they come in the same order around B, -1 when they
        come in the opposite one
*/
void Classifier::findPair(java::ArrayList<_SetOperationCurveRay*>& aroundA,
    java::ArrayList<_SetOperationCurveRay*>& aroundB, int foundRef[2])
{
    int n = aroundA.size();
    bool isFound = false;
    int i;
    int order;

    for ( i = 0; i < n; i++ ) {
        /// BORROW: element of `aroundA`; valid in this function; never deleted here.
        _SetOperationCurveRay* firstRef = aroundA.get(i);
        /// BORROW: element of `aroundA`; valid in this function; never deleted here.
        _SetOperationCurveRay* secondRef = aroundA.get((i + 1) % n);
        int j = aroundB.indexOf(firstRef);
        for ( order = 1; order >= -1; order -= 2 ) {
            if ( aroundB.get((j + order + n) % n) != secondRef ) {
                continue;
            }
            // Better when the result takes one of the two parts
            // between the rays: the null edge then joins that part to
            // the rest, and the vertex of the result stays one.
            bool keptA = isKept(A, firstRef->getInsideAfter()[A]);
            bool keptB = isKept(B, order == 1 ?
                firstRef->getInsideAfter()[B] : firstRef->getInsideBefore()[B]);
            if ( keptA != keptB ) {
                foundRef[0] = i;
                foundRef[1] = order;
                return;
            }
            if ( !isFound ) {
                isFound = true;
                foundRef[0] = i;
                foundRef[1] = order;
            }
        }
    }
    if ( !isFound ) {
        throw SolidOperationFailedException(
            java::String("Boolean operation: the intersection curve "
                "crosses itself at ") +
            positionText(aroundA.get(0)->getPosition()));
    }
}

/**
The spokes and rays around a neighborhood, in walking order. An edge
along which the curve runs stays with the surface inside the other
solid: the ray goes to its other side. The choice is free, but it must
be the same at the two ends of the edge.
*/
java::ArrayList<Classifier::_Token> Classifier::tokensAround(
    _Contact* contactRef, int solid)
{
    /// BORROW: element of `side`; valid in this function; never deleted here.
    _SetOperationNeighborhood* sideRef = contactRef->side[solid];
    java::ArrayList<_SetOperationCurveRay*>& rays = contactRef->around[solid];
    java::ArrayList<_Token> tokens;
    int next = 0;
    int i;

    for ( i = 0; i < sideRef->numberOfSectors(); i++ ) {
        while ( next < rays.size() && rays.get(next)->getPlace()[solid] == i &&
                !rays.get(next)->getAlongSpoke()[solid] ) {
            tokens.add(_Token(nullptr, rays.get(next)));
            next++;
        }
        /// BORROW: element of `rays`; valid in this function; never deleted here.
        _SetOperationCurveRay* alongRef = next < rays.size() &&
            rays.get(next)->getPlace()[solid] == i ? rays.get(next) : nullptr;
        if ( alongRef != nullptr ) {
            next++;
            if ( !alongRef->getInsideBefore()[solid] ) {
                tokens.add(_Token(nullptr, alongRef));
            }
        }
        if ( sideRef->getFace() == nullptr ) {
            tokens.add(_Token(sideRef->getSpokes().get(i), nullptr));
        }
        if ( alongRef != nullptr && alongRef->getInsideBefore()[solid] ) {
            tokens.add(_Token(nullptr, alongRef));
        }
    }
    return tokens;
}

int Classifier::nextVertexId(int solid)
{
    return _PolyhedralBoundedSolidIdNamespace::nextVertexId(solidsRef[solid],
        solidsRef[1 - solid], idNamespaceRef);
}

/**
Adds a vertex inside a face, as a ring of its own, and its only
half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
*/
_PolyhedralBoundedSolidVertex* Classifier::pointInsideFace(int solid,
    _SetOperationNeighborhood* sideRef, java::ArrayList<_Token>& tokens)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::previous`, result of
    /// `_PolyhedralBoundedSolidLoop::getBoundaryStartHalfEdge`; valid in this function; never
    /// deleted here.
    _PolyhedralBoundedSolidHalfEdge* heRef =
        sideRef->getFace()->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    PolyhedralBoundedSolidEulerOperators::lmev(solidsRef[solid], heRef, heRef,
        nextVertexId(solid), sideRef->getPosition());
    heRef = heRef->previous();
    PolyhedralBoundedSolidEulerOperators::lkemr(solidsRef[solid],
        heRef->mirrorHalfEdge(), heRef);
    tokens.add(_Token(heRef, nullptr));
    return heRef->getStartingVertex();
}

int Classifier::indexOf(java::ArrayList<_Token>& tokens,
    _SetOperationCurveRay* rayRef)
{
    int i;

    for ( i = 0; i < tokens.size(); i++ ) {
        if ( tokens.get(i).rayRef == rayRef ) {
            return i;
        }
    }
    return -1;
}

/**
Separates with a null edge what is between the rays `firstRef` and
`secondRef` around a vertex from the rest, and replaces it in `tokens` by
the null edge. No other ray is between them.
@return the vertex that stays with the rest
*/
_PolyhedralBoundedSolidVertex* Classifier::separate(int solid,
    java::ArrayList<_Token>& tokens, _SetOperationCurveRay* firstRef,
    _SetOperationCurveRay* secondRef, _PolyhedralBoundedSolidVertex* centerRef)
{
    java::ArrayList<_Token> rest;
    /// BORROW: `halfEdgeRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstInsideRef = nullptr;
    /// BORROW: `halfEdgeRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* firstOutsideRef = nullptr;
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::previous`, result of
    /// `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* toRestRef;
    int n = tokens.size();
    int start = indexOf(tokens, firstRef);
    bool between = true;
    int i;

    for ( i = 1; i < n; i++ ) {
        _Token token = tokens.get((start + i) % n);
        if ( token.rayRef == secondRef ) {
            between = false;
            continue;
        }
        if ( between ) {
            if ( firstInsideRef == nullptr ) {
                firstInsideRef = token.halfEdgeRef;
            }
            continue;
        }
        if ( firstOutsideRef == nullptr ) {
            firstOutsideRef = token.halfEdgeRef;
        }
        rest.add(token);
    }

    bool isStrut = firstInsideRef == nullptr || firstOutsideRef == nullptr;
    /// BORROW: `firstInsideRef`, `firstOutsideRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* fromRef =
        firstInsideRef != nullptr ? firstInsideRef : firstOutsideRef;
    /// BORROW: `firstInsideRef`, `firstOutsideRef`; valid in this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* toRef =
        firstOutsideRef != nullptr ? firstOutsideRef : firstInsideRef;
    PolyhedralBoundedSolidEulerOperators::lmev(solidsRef[solid], fromRef, toRef,
        nextVertexId(solid), centerRef->getPosition());
    toRestRef = toRef->previous();

    // `toRest` starts at the new vertex. The new vertex takes what is
    // between the rays, except when that is everything the vertex had:
    // then the new one stays alone with the rest.
    /// BORROW: `toRestRef`, result of `_PolyhedralBoundedSolidHalfEdge::mirrorHalfEdge`; valid in
    /// this function; never deleted here.
    _PolyhedralBoundedSolidHalfEdge* fromRestRef = toRestRef->mirrorHalfEdge();
    if ( isStrut && firstInsideRef != nullptr ) {
        fromRestRef = toRestRef;
        toRestRef = fromRestRef->mirrorHalfEdge();
    }
    firstRef->getEnd()[solid] = fromRestRef;
    secondRef->getEnd()[solid] = toRestRef;
    ctx.getInsideByVertex().put(toRestRef->getStartingVertex(),
        firstRef->getInsideAfter()[solid]);
    tokens.clear();
    tokens.add(_Token(fromRestRef, nullptr));
    for ( i = 0; i < rest.size(); i++ ) {
        // A vertex without edges gives its half-edge to the null edge
        if ( rest.get(i).halfEdgeRef != fromRestRef ) {
            tokens.add(rest.get(i));
        }
    }
    return fromRestRef->getStartingVertex();
}
