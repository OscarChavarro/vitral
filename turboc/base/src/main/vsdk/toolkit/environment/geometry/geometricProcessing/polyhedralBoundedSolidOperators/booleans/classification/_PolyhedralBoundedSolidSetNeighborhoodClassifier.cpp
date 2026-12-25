//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <float.h>
#include <math.h>

#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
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

static const int A = _SetOperationCurveRay::A;
static const int B = _SetOperationCurveRay::B;

static const int OUT = 0;
static const int IN = 1;
static const int ON_SAME = 2;
static const int ON_OPPOSITE = 3;

/** Sine under which two planes are told apart by their contacts. */
static const double NEARLY_PARALLEL = 0.1;

/** Difference with a half turn under which a sector is straight. */
static const double STRAIGHT = 1.0e-3;

Classifier::_Contact::_Contact()
    : face(NULL)
{
    int k;

    for ( k = 0; k < 2; k++ ) {
        side[k] = NULL;
        vertex[k] = NULL;
    }
}

Classifier::_Contact::~_Contact()
{
    delete side[A];
    delete side[B];
}

void Classifier::_Contact::addCoplanarFaces(
    _PolyhedralBoundedSolidFace* faceOfA, _PolyhedralBoundedSolidFace* faceOfB)
{
    coplanarOfA.add(faceOfA);
    coplanarOfB.add(faceOfB);
}

void Classifier::_Contact::buildNeighborhoods(
    _SetOperationNeighborhood::FaceNormals& normals)
{
    int k;

    for ( k = 0; k < 2; k++ ) {
        side[k] = vertex[k] != NULL ?
            new _SetOperationNeighborhood(vertex[k], normals) :
            new _SetOperationNeighborhood(face, vertex[1 - k]->getPosition(),
                normals);
    }
}

_PolyhedralBoundedSolidSetNeighborhoodClassifier::
    _PolyhedralBoundedSolidSetNeighborhoodClassifier(int op,
    PolyhedralBoundedSolid* solidA, PolyhedralBoundedSolid* solidB,
    _SetOperationContext& ctx)
    : operation(op), ctx(ctx)
{
    solids[A] = solidA;
    solids[B] = solidB;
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
    _PolyhedralBoundedSolidVertex* v)
{
    _PolyhedralBoundedSolidVertex** found = vertexContacts.get(v);

    return found == NULL ? NULL : *found;
}

_PolyhedralBoundedSolidFace* Classifier::faceContactOf(
    _PolyhedralBoundedSolidVertex* v)
{
    _PolyhedralBoundedSolidFace** found = faceContacts.get(v);

    return found == NULL ? NULL : *found;
}

Classifier::_Contact* Classifier::contactAt(_PolyhedralBoundedSolidVertex* v)
{
    _Contact** found = contactOf.get(v);

    return found == NULL ? NULL : *found;
}

Classifier::_Contact* Classifier::newContact()
{
    _Contact* contact = new _Contact();

    ownedContacts.add(contact);
    return contact;
}

void Classifier::classify(int op, PolyhedralBoundedSolid* solidA,
    PolyhedralBoundedSolid* solidB, _SetOperationContext& ctx)
{
    _PolyhedralBoundedSolidSetNeighborhoodClassifier classifier(op, solidA,
        solidB, ctx);
    ArrayList<_Contact*> contacts = classifier.contacts();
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

ArrayList<Classifier::_Contact*> Classifier::contacts()
{
    ArrayList<_Contact*> contacts;
    int i;

    for ( i = 0; i < ctx.getSonvv().size(); i++ ) {
        _PolyhedralBoundedSolidSetOperatorVertexVertex found =
            ctx.getSonvv().get(i);
        if ( !isFree(found.getVa()) || !isFree(found.getVb()) ) {
            continue;
        }
        vertexContacts.put(found.getVa(), found.getVb());
        vertexContacts.put(found.getVb(), found.getVa());
        _Contact* contact = newContact();
        contact->vertex[A] = found.getVa();
        contact->vertex[B] = found.getVb();
        contacts.add(contact);
    }
    for ( i = 0; i < ctx.getSonva().size(); i++ ) {
        addVertexOnFace(ctx.getSonva().get(i), A, contacts);
    }
    for ( i = 0; i < ctx.getSonvb().size(); i++ ) {
        addVertexOnFace(ctx.getSonvb().get(i), B, contacts);
    }
    for ( i = 0; i < contacts.size(); i++ ) {
        _Contact* contact = contacts.get(i);
        contact->buildNeighborhoods(faceNormals);
        contactOf.put(contact->vertex[A], contact);
        contactOf.put(contact->vertex[B], contact);
    }
    contactOf.remove((_PolyhedralBoundedSolidVertex *)NULL);
    for ( i = 0; i < contacts.size(); i++ ) {
        findCoplanarFaces(contacts.get(i));
    }
    return contacts;
}

/**
A vertex touches the other solid at one element. Inside the tolerance
band generate can report a second one, next to the first.
*/
BOOLEAN Classifier::isFree(_PolyhedralBoundedSolidVertex* v)
{
    return !vertexContacts.containsKey(v) && !faceContacts.containsKey(v);
}

void Classifier::addVertexOnFace(
    _PolyhedralBoundedSolidSetOperatorVertexFace& found, int solidOfVertex,
    ArrayList<_Contact*>& contacts)
{
    if ( !isFree(found.getV()) ) {
        return;
    }
    faceContacts.put(found.getV(), found.getF());
    _Contact* contact = newContact();
    contact->vertex[solidOfVertex] = found.getV();
    contact->face = found.getF();
    contacts.add(contact);
}

/** True when generate found the vertex in contact with the face. */
BOOLEAN Classifier::touches(_PolyhedralBoundedSolidVertex* v,
    _PolyhedralBoundedSolidFace* face)
{
    _PolyhedralBoundedSolidVertex* other = vertexContactOf(v);

    if ( other == NULL ) {
        return faceContactOf(v) == face;
    }
    _PolyhedralBoundedSolidHalfEdge* he = other->getEmanatingHalfEdge();
    do {
        if ( he->getParentLoop()->getParentFace() == face ) {
            return TRUE;
        }
        he = he->mirrorHalfEdge()->next();
    } while ( he != other->getEmanatingHalfEdge() );
    return FALSE;
}

//= Relative position of two sectors =======================================

/**
Finds the pairs of faces that lie on one plane where they overlap around
a contact. The overlap is a polygon, and the two faces are on one plane
there when all its corners are contacts. Away from it the faces can be
apart, when there is a small angle between them.
*/
void Classifier::findCoplanarFaces(_Contact* contact)
{
    _SetOperationNeighborhood* a = contact->side[A];
    _SetOperationNeighborhood* b = contact->side[B];
    int i;
    int j;
    int k;

    for ( i = 0; i < a->numberOfSectors(); i++ ) {
        for ( j = 0; j < b->numberOfSectors(); j++ ) {
            _PolyhedralBoundedSolidFace* faceOfA = a->faceOfSector(i);
            _PolyhedralBoundedSolidFace* faceOfB = b->faceOfSector(j);
            double sine = a->getNormals().get(i).crossProduct(b->getNormals().get(j))
                .length();
            if ( areCoplanar(contact, faceOfA, faceOfB) ||
                 sine >= NEARLY_PARALLEL ) {
                continue;
            }
            if ( sine <= ctx.getReachFactor() *
                     numericContext.unitVectorTolerance() ) {
                contact->addCoplanarFaces(faceOfA, faceOfB);
            }
            else if ( haveDifferentDirections(
                          sharedSpokes(contact, faceOfA, faceOfB)) ) {
                ArrayList<_Contact*> corners = cornersOfOverlap(contact,
                    faceOfA, faceOfB);
                for ( k = 0; k < corners.size(); k++ ) {
                    corners.get(k)->addCoplanarFaces(faceOfA, faceOfB);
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
ArrayList<Classifier::_Contact*> Classifier::cornersOfOverlap(_Contact* first,
    _PolyhedralBoundedSolidFace* faceOfA, _PolyhedralBoundedSolidFace* faceOfB)
{
    ArrayList<_Contact*> corners;
    int i;
    int j;

    corners.add(first);
    for ( i = 0; i < corners.size(); i++ ) {
        ArrayList<_PolyhedralBoundedSolidHalfEdge*> shared =
            sharedSpokes(corners.get(i), faceOfA, faceOfB);
        _Contact* neighbor = NULL;
        BOOLEAN hasTwo = FALSE;
        for ( j = 0; j < shared.size(); j++ ) {
            _Contact* next = contactAt(
                shared.get(j)->next()->getStartingVertex());
            hasTwo = hasTwo || (neighbor != NULL && next != neighbor);
            neighbor = next;
            if ( !corners.contains(next) ) {
                corners.add(next);
            }
        }
        if ( !hasTwo ) {
            corners.clear();
            return corners;
        }
    }
    return corners;
}

BOOLEAN Classifier::haveDifferentDirections(
    const ArrayList<_PolyhedralBoundedSolidHalfEdge*>& spokes)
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
                     Math::max(u.length(), v.length()) ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/** Spokes of either face that go along both faces. */
ArrayList<_PolyhedralBoundedSolidHalfEdge*> Classifier::sharedSpokes(
    _Contact* contact, _PolyhedralBoundedSolidFace* faceOfA,
    _PolyhedralBoundedSolidFace* faceOfB)
{
    ArrayList<_PolyhedralBoundedSolidHalfEdge*> shared;

    addSharedSpokes(contact->side[A], faceOfA, faceOfB, shared);
    addSharedSpokes(contact->side[B], faceOfB, faceOfA, shared);
    return shared;
}

void Classifier::addSharedSpokes(_SetOperationNeighborhood* side,
    _PolyhedralBoundedSolidFace* own, _PolyhedralBoundedSolidFace* other,
    ArrayList<_PolyhedralBoundedSolidHalfEdge*>& shared)
{
    int i;

    for ( i = 0; i < side->getSpokes().size(); i++ ) {
        if ( (side->faceOfSector(i) == own ||
              side->faceOfSector(side->nextSector(i)) == own) &&
             touches(side->spokeEnd(i), other) ) {
            shared.add(side->getSpokes().get(i));
        }
    }
}

BOOLEAN Classifier::areCoplanar(_Contact* contact,
    _PolyhedralBoundedSolidFace* faceOfA, _PolyhedralBoundedSolidFace* faceOfB)
{
    int i;

    for ( i = 0; i < contact->coplanarOfA.size(); i++ ) {
        if ( contact->coplanarOfA.get(i) == faceOfA &&
             contact->coplanarOfB.get(i) == faceOfB ) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN Classifier::areCoplanar(_Contact* contact, int solid, int sector,
    int otherSector)
{
    _PolyhedralBoundedSolidFace* own =
        contact->side[solid]->faceOfSector(sector);
    _PolyhedralBoundedSolidFace* other =
        contact->side[1 - solid]->faceOfSector(otherSector);

    return solid == A ? areCoplanar(contact, own, other) :
        areCoplanar(contact, other, own);
}

/**
Side of the plane of a sector on which a spoke of the other solid goes:
1 outwards, -1 inwards, 0 along it. What generate found in contact with
the face goes along it.
*/
int Classifier::sideOfSpoke(_SetOperationNeighborhood* own, int spoke,
    _SetOperationNeighborhood* other, int otherSector)
{
    if ( touches(own->spokeEnd(spoke), other->faceOfSector(otherSector)) ) {
        return 0;
    }
    double height = own->getSpokeVectors().get(spoke).dotProduct(
        other->getNormals().get(otherSector));

    return height > 0.0 ? 1 : (height < 0.0 ? -1 : 0);
}

//= Rays of the curve ======================================================

void Classifier::findRays(_Contact* contact)
{
    _SetOperationNeighborhood* a = contact->side[A];
    _SetOperationNeighborhood* b = contact->side[B];
    ArrayList<_SetOperationCurveRay*> meetings;
    int i;
    int j;

    for ( i = 0; i < a->getSpokes().size(); i++ ) {
        j = spokeAlong(a, i, b);
        if ( j >= 0 ) {
            meetings.add(meeting(contact, a->getSpokeVectors().get(i), i, TRUE,
                j, TRUE));
            continue;
        }
        j = sectorAlong(a, i, b);
        if ( j >= 0 ) {
            meetings.add(meeting(contact, a->getSpokeVectors().get(i), i, TRUE,
                j, FALSE));
        }
    }
    for ( j = 0; j < b->getSpokes().size(); j++ ) {
        if ( spokeAlong(b, j, a) < 0 ) {
            i = sectorAlong(b, j, a);
            if ( i >= 0 ) {
                meetings.add(meeting(contact, b->getSpokeVectors().get(j), i,
                    FALSE, j, TRUE));
            }
        }
    }
    for ( i = 0; i < a->numberOfSectors(); i++ ) {
        for ( j = 0; j < b->numberOfSectors(); j++ ) {
            addCrossing(contact, i, j, 1, meetings);
            addCrossing(contact, i, j, -1, meetings);
        }
    }

    for ( i = 0; i < meetings.size(); i++ ) {
        _SetOperationCurveRay* ray = meetings.get(i);
        BOOLEAN crossesA = ray->getInsideBefore()[A] != ray->getInsideAfter()[A];
        BOOLEAN crossesB = ray->getInsideBefore()[B] != ray->getInsideAfter()[B];
        if ( crossesA != crossesB ) {
            String message = String("Boolean operation: the two solids disagree "
                    "about the intersection curve at ") +
                positionText(ray->getPosition());
            throw SolidOperationFailedException(message);
        }
        if ( crossesA ) {
            contact->around[A].add(ray);
            contact->around[B].add(ray);
        }
        else if ( isKept(A, ray->getInsideBefore()[A]) &&
                  isKept(B, ray->getInsideBefore()[B]) ) {
            NonManifoldBooleanResultException rejection =
                touching(ray->getPosition(), "along an edge");
            throw rejection;
        }
    }
    sortAround(contact, A);
    sortAround(contact, B);
    if ( contact->around[A].isEmpty() ) {
        checkIsolatedContact(contact, meetings);
    }
    else {
        checkSingleNeighborhood(contact);
    }
}

/** Spoke of `other` with the same two ends as that of `own`, or -1. */
int Classifier::spokeAlong(_SetOperationNeighborhood* own, int spoke,
    _SetOperationNeighborhood* other)
{
    _PolyhedralBoundedSolidVertex* end =
        vertexContactOf(own->spokeEnd(spoke));
    int i;

    for ( i = 0; end != NULL && i < other->getSpokes().size(); i++ ) {
        if ( other->spokeEnd(i) == end ) {
            return i;
        }
    }
    return -1;
}

/**
Sector of `other` that contains the spoke of `own`, or -1. The spoke is
along none of the spokes of `other`. Its end touches the face: generate
has divided the edges where they leave it.
*/
int Classifier::sectorAlong(_SetOperationNeighborhood* own, int spoke,
    _SetOperationNeighborhood* other)
{
    Vector3Dd vector = own->getSpokeVectors().get(spoke);
    double best = DBL_MAX;
    int found = -1;
    int i;

    for ( i = 0; i < other->numberOfSectors(); i++ ) {
        double distance = fabs(vector.dotProduct(
            other->getNormals().get(i)));
        if ( distance < best &&
             touches(own->spokeEnd(spoke), other->faceOfSector(i)) &&
             other->sectorContains(i, vector) ) {
            best = distance;
            found = i;
        }
    }
    return found;
}

_SetOperationCurveRay* Classifier::meeting(_Contact* contact,
    const Vector3Dd& vector, int placeA, BOOLEAN alongSpokeA, int placeB,
    BOOLEAN alongSpokeB)
{
    _SetOperationCurveRay* ray = ctx.newRay(
        contact->side[A]->getPosition(), Vector3Dd(vector).normalized());
    int k;

    ray->getPlace()[A] = placeA;
    ray->getPlace()[B] = placeB;
    ray->getAlongSpoke()[A] = alongSpokeA;
    ray->getAlongSpoke()[B] = alongSpokeB;
    for ( k = 0; k < 2; k++ ) {
        if ( !ray->getAlongSpoke()[k] ) {
            ray->getAngle()[k] = contact->side[k]->angleInSector(ray->getPlace()[k],
                ray->getDirection());
            ray->getFace()[k] = contact->side[k]->faceOfSector(ray->getPlace()[k]);
        }
    }
    if ( alongSpokeA ) {
        nameEdge(ray, _SetOperationCurveRay::ALONG_EDGE_OF_A,
            contact->side[A]->getSpokes().get(placeA));
    }
    else if ( alongSpokeB ) {
        nameEdge(ray, _SetOperationCurveRay::ALONG_EDGE_OF_B,
            contact->side[B]->getSpokes().get(placeB));
    }
    else {
        ray->setSegmentKind(_SetOperationCurveRay::ACROSS_TWO_FACES);
        ray->setSegmentId1(ray->getFace()[A]->getId());
        ray->setSegmentId2(ray->getFace()[B]->getId());
    }
    if ( alongSpokeA || alongSpokeB ) {
        classifySides(contact, ray);
    }
    return ray;
}

void Classifier::nameEdge(_SetOperationCurveRay* ray, int kind,
    _PolyhedralBoundedSolidHalfEdge* he)
{
    int first = he->getStartingVertex()->getId();
    int second = he->next()->getStartingVertex()->getId();

    ray->setSegmentKind(kind);
    ray->setSegmentId1(Math::min(first, second));
    ray->setSegmentId2(Math::max(first, second));
}

/**
Adds the line of sector `i` of A and sector `j` of B, in one of its two
directions, when it goes through the inside of both. On each solid it
leaves the spokes of the sector on the two sides of the plane of the
other one, so only the sides are looked at.
*/
void Classifier::addCrossing(_Contact* contact, int i, int j, int sign,
    ArrayList<_SetOperationCurveRay*>& meetings)
{
    if ( areCoplanar(contact, A, i, j) ||
         !crosses(contact, A, i, j, sign) ||
         !crosses(contact, B, j, i, -sign) ) {
        return;
    }
    _SetOperationCurveRay* ray = meeting(contact,
        contact->side[A]->getNormals().get(i).crossProduct(
            contact->side[B]->getNormals().get(j)).multiply(sign), i, FALSE, j,
        FALSE);
    ray->getInsideBefore()[A] = sign > 0;
    ray->getInsideAfter()[A] = sign < 0;
    ray->getInsideBefore()[B] = sign < 0;
    ray->getInsideAfter()[B] = sign > 0;
    meetings.add(ray);
}

/**
True when the sector of `solid` contains the direction `sign` times its
normal by the one of the sector of the other solid.
*/
BOOLEAN Classifier::crosses(_Contact* contact, int solid, int sector,
    int otherSector, int sign)
{
    _SetOperationNeighborhood* own = contact->side[solid];
    _SetOperationNeighborhood* other = contact->side[1 - solid];

    if ( own->getFace() != NULL ) {
        return TRUE;
    }
    BOOLEAN afterOwnSpoke = sign * sideOfSpoke(own, sector, other,
        otherSector) > 0;
    BOOLEAN beforePreviousSpoke = sign * sideOfSpoke(own,
        own->previousSpoke(sector), other, otherSector) < 0;
    return own->angleOfSector(sector) > M_PI + STRAIGHT ?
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
void Classifier::classifySides(_Contact* contact, _SetOperationCurveRay* ray)
{
    Vector3Dd axis;
    double angle[2][2];
    int coplanarWith[2][2] = { { -1, -1 }, { -1, -1 } };
    int k;
    int h;
    int g;

    for ( k = 0; k < 2; k++ ) {
        for ( h = 0; h < 2; h++ ) {
            Vector3Dd plane = halfPlane(contact->side[k], ray, k, h);
            if ( k == 0 && h == 0 ) {
                axis = plane;
            }
            angle[k][h] = turn(axis, plane, ray->getDirection());
        }
    }
    for ( h = 0; h < 2; h++ ) {
        for ( g = 0; g < 2; g++ ) {
            int i = sectorOf(contact->side[A], ray, A, h);
            int j = sectorOf(contact->side[B], ray, B, g);
            BOOLEAN isSame = contact->side[A]->getNormals().get(i).dotProduct(
                contact->side[B]->getNormals().get(j)) > 0.0;
            double difference = wrapped(angle[A][h] - angle[B][g]);
            if ( fabs(difference) > NEARLY_PARALLEL ) {
                continue;
            }
            if ( areCoplanar(contact, A, i, j) ) {
                angle[A][h] = angle[B][g];
                coplanarWith[A][h] = isSame ? ON_SAME : ON_OPPOSITE;
                coplanarWith[B][g] = coplanarWith[A][h];
                continue;
            }
            // Outwards of B is counterclockwise of its first half-plane
            // and clockwise of the second one
            int side = sideOfHalfPlane(contact, ray, h, i, j);
            if ( (g == 0 ? side : -side) * difference < 0.0 ) {
                angle[A][h] = angle[B][g] - difference;
            }
        }
    }
    for ( k = 0; k < 2; k++ ) {
        ray->getInsideBefore()[k] = countsAsInside(k, stateOf(angle,
            coplanarWith, k, 0), operation);
        ray->getInsideAfter()[k] = countsAsInside(k, stateOf(angle,
            coplanarWith, k, 1), operation);
    }
}

int Classifier::stateOf(double angle[2][2], int coplanarWith[2][2],
    int solid, int which)
{
    const double* other = angle[1 - solid];

    if ( coplanarWith[solid][which] >= 0 ) {
        return coplanarWith[solid][which];
    }
    return positive(angle[solid][which] - other[1]) <
        positive(other[0] - other[1]) ? IN : OUT;
}

int Classifier::sectorOf(_SetOperationNeighborhood* side,
    _SetOperationCurveRay* ray, int solid, int which)
{
    return which == 1 && ray->getAlongSpoke()[solid] ?
        side->nextSector(ray->getPlace()[solid]) : ray->getPlace()[solid];
}

Vector3Dd Classifier::halfPlane(_SetOperationNeighborhood* side,
    _SetOperationCurveRay* ray, int solid, int which)
{
    Vector3Dd normal = side->getNormals().get(sectorOf(side, ray, solid,
        which));

    return (which == 0 ? normal.crossProduct(ray->getDirection()) :
        ray->getDirection().crossProduct(normal)).normalized();
}

/**
Side of the plane of sector `j` of B on which half-plane `which` of A
lies, taken from the other spoke of its sector `i`; 0 when that spoke
does not tell.
*/
int Classifier::sideOfHalfPlane(_Contact* contact, _SetOperationCurveRay* ray,
    int which, int i, int j)
{
    _SetOperationNeighborhood* a = contact->side[A];

    if ( !ray->getAlongSpoke()[A] ) {
        return 0;
    }
    double angle = a->angleOfSector(i);
    if ( fabs(angle - M_PI) < STRAIGHT ) {
        return 0;
    }
    int side = sideOfSpoke(a, which == 0 ? a->previousSpoke(i) : i,
        contact->side[B], j);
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
    return positive(atan2(axis.crossProduct(from).dotProduct(to),
        from.dotProduct(to)));
}

BOOLEAN Classifier::countsAsInside(int solid, int state, int op)
{
    if ( state == IN || state == OUT ) {
        return state == IN;
    }
    if ( op == UNION ) {
        return solid == B || state == ON_OPPOSITE;
    }
    return solid == A && state == ON_SAME;
}

BOOLEAN Classifier::sharedSurfaceCountsAsInside(int solid, BOOLEAN sameOrientation,
    int op)
{
    return countsAsInside(solid, sameOrientation ? ON_SAME : ON_OPPOSITE,
        op);
}

BOOLEAN Classifier::isKept(int solid, BOOLEAN inside, int op)
{
    return inside == (solid == A ? op == INTERSECTION : op != UNION);
}

BOOLEAN Classifier::isKept(int solid, BOOLEAN inside)
{
    return isKept(solid, inside, operation);
}

//= Order of the rays around each neighborhood =============================

BOOLEAN Classifier::comesBefore(_SetOperationCurveRay* first,
    _SetOperationCurveRay* second, int solid)
{
    if ( first->getPlace()[solid] != second->getPlace()[solid] ) {
        return first->getPlace()[solid] < second->getPlace()[solid];
    }
    if ( first->getAlongSpoke()[solid] != second->getAlongSpoke()[solid] ) {
        return second->getAlongSpoke()[solid];
    }
    return first->getAngle()[solid] > second->getAngle()[solid];
}

void Classifier::sortAround(_Contact* contact, int solid)
{
    ArrayList<_SetOperationCurveRay*>& rays = contact->around[solid];
    int n = rays.size();
    int i;
    int j;

    for ( i = 1; i < n; i++ ) {
        _SetOperationCurveRay* ray = rays.get(i);
        for ( j = i; j > 0 && comesBefore(ray, rays.get(j - 1), solid);
              j-- ) {
            rays.set(j, rays.get(j - 1));
        }
        rays.set(j, ray);
    }
    for ( i = 0; i < n; i++ ) {
        if ( rays.get(i)->getInsideAfter()[solid] !=
             rays.get((i + 1) % n)->getInsideBefore()[solid] ) {
            String message = String("Boolean operation: inconsistent sides around "
                    "the contact point ") +
                positionText(rays.get(i)->getPosition()) + " of solid " +
                (solid == A ? "A" : "B");
            throw SolidOperationFailedException(message);
        }
    }
}

//= Contacts that make the result non-manifold =============================

NonManifoldBooleanResultException Classifier::touching(const Vector3Dd& point,
    const char* how)
{
    String message =
        String("The parts of the two solids that make the result "
            "touch only ") +
        how + " at " + positionText(point) +
        ": the result is non-manifold; rejected";
    return NonManifoldBooleanResultException(message);
}

/**
A contact that the curve does not pass through. The whole neighborhood
of each solid is on one side; when the result takes both, it has two
sheets of surface at the point.
*/
void Classifier::checkIsolatedContact(_Contact* contact,
    ArrayList<_SetOperationCurveRay*>& meetings)
{
    BOOLEAN insideA;
    BOOLEAN insideB;

    if ( !meetings.isEmpty() ) {
        // Kept on both sides has been rejected for each meeting
        return;
    }
    insideA = contact->side[B]->pointsInside(
        contact->side[A]->directionInSector(0, 0.5));
    insideB = contact->side[A]->pointsInside(
        contact->side[B]->directionInSector(0, 0.5));
    if ( isKept(A, insideA) && isKept(B, insideB) ) {
        NonManifoldBooleanResultException rejection =
            touching(contact->side[A]->getPosition(), "at a point");
        throw rejection;
    }
}

/**
The sectors that the result takes from both solids are linked by the
rays. They must make one neighborhood: with more than one, sheets of
surface that are not joined meet at the point.
*/
void Classifier::checkSingleNeighborhood(_Contact* contact)
{
    ArrayList<_SetOperationCurveRay*>& aroundA = contact->around[A];
    _SetOperationCurveRay* start = aroundA.get(0);
    _SetOperationCurveRay* ray = start;
    int steps = 0;

    do {
        ray = acrossKept(contact, ray, A);
        ray = acrossKept(contact, ray, B);
        steps += 2;
    } while ( ray != start && steps <= aroundA.size() );
    if ( steps != aroundA.size() ) {
        NonManifoldBooleanResultException rejection =
            touching(start->getPosition(), "at a point");
        throw rejection;
    }
}

/** The ray at the other end of the kept sectors next to `ray`. */
_SetOperationCurveRay* Classifier::acrossKept(_Contact* contact,
    _SetOperationCurveRay* ray, int solid)
{
    ArrayList<_SetOperationCurveRay*>& rays = contact->around[solid];
    int i = rays.indexOf(ray);
    int n = rays.size();

    return isKept(solid, ray->getInsideAfter()[solid]) ?
        rays.get((i + 1) % n) : rays.get((i + n - 1) % n);
}

//= Null edges =============================================================

void Classifier::insertNullEdges(_Contact* contact)
{
    ArrayList<_SetOperationCurveRay*>& aroundA = contact->around[A];
    ArrayList<_SetOperationCurveRay*>& aroundB = contact->around[B];
    ArrayList<_Token> tokens[2];
    _PolyhedralBoundedSolidVertex* center[2];
    int k;

    if ( aroundA.isEmpty() ) {
        return;
    }
    for ( k = 0; k < 2; k++ ) {
        tokens[k] = tokensAround(contact, k);
        center[k] = contact->vertex[k] != NULL ? contact->vertex[k] :
            pointInsideFace(k, contact->side[k], tokens[k]);
    }
    while ( !aroundA.isEmpty() ) {
        int pair[2];

        findPair(aroundA, aroundB, pair);
        _SetOperationCurveRay* first = aroundA.get(pair[0]);
        _SetOperationCurveRay* second =
            aroundA.get((pair[0] + 1) % aroundA.size());
        _SetOperationCurveRay* firstB = pair[1] == 1 ? first : second;
        _SetOperationCurveRay* secondB = pair[1] == 1 ? second : first;

        center[A] = separate(A, tokens[A], first, second, center[A]);
        center[B] = separate(B, tokens[B], firstB, secondB, center[B]);
        ctx.getSonea().add(first->getEnd()[A]->getParentEdge());
        ctx.getSoneb().add(first->getEnd()[B]->getParentEdge());
        ctx.getRays().add(first);
        ctx.getRays().add(second);
        aroundA.remove(first);
        aroundA.remove(second);
        aroundB.remove(first);
        aroundB.remove(second);
        ctx.getInsideByVertex().put(center[A],
            first->getInsideBefore()[A]);
        ctx.getInsideByVertex().put(center[B],
            firstB->getInsideBefore()[B]);
    }
}

/**
Two rays next to each other around both neighborhoods, so that the part
between them can be separated on each solid without crossing the rest
of the curve.
@param found index in `aroundA` of the first one, the second being the next;
        and 1 when they come in the same order around B, -1 when they
        come in the opposite one
*/
void Classifier::findPair(ArrayList<_SetOperationCurveRay*>& aroundA,
    ArrayList<_SetOperationCurveRay*>& aroundB, int found[2])
{
    int n = aroundA.size();
    BOOLEAN isFound = FALSE;
    int i;
    int order;

    for ( i = 0; i < n; i++ ) {
        _SetOperationCurveRay* first = aroundA.get(i);
        _SetOperationCurveRay* second = aroundA.get((i + 1) % n);
        int j = aroundB.indexOf(first);
        for ( order = 1; order >= -1; order -= 2 ) {
            if ( aroundB.get((j + order + n) % n) != second ) {
                continue;
            }
            // Better when the result takes one of the two parts
            // between the rays: the null edge then joins that part to
            // the rest, and the vertex of the result stays one.
            BOOLEAN keptA = isKept(A, first->getInsideAfter()[A]);
            BOOLEAN keptB = isKept(B, order == 1 ?
                first->getInsideAfter()[B] : first->getInsideBefore()[B]);
            if ( keptA != keptB ) {
                found[0] = i;
                found[1] = order;
                return;
            }
            if ( !isFound ) {
                isFound = TRUE;
                found[0] = i;
                found[1] = order;
            }
        }
    }
    if ( !isFound ) {
        String message = String("Boolean operation: the intersection curve "
                "crosses itself at ") +
            positionText(aroundA.get(0)->getPosition());
        throw SolidOperationFailedException(message);
    }
}

/**
The spokes and rays around a neighborhood, in walking order. An edge
along which the curve runs stays with the surface inside the other
solid: the ray goes to its other side. The choice is free, but it must
be the same at the two ends of the edge.
*/
ArrayList<Classifier::_Token> Classifier::tokensAround(
    _Contact* contact, int solid)
{
    _SetOperationNeighborhood* side = contact->side[solid];
    ArrayList<_SetOperationCurveRay*>& rays = contact->around[solid];
    ArrayList<_Token> tokens;
    int next = 0;
    int i;

    for ( i = 0; i < side->numberOfSectors(); i++ ) {
        while ( next < rays.size() && rays.get(next)->getPlace()[solid] == i &&
                !rays.get(next)->getAlongSpoke()[solid] ) {
            tokens.add(_Token(NULL, rays.get(next)));
            next++;
        }
        _SetOperationCurveRay* along = next < rays.size() &&
            rays.get(next)->getPlace()[solid] == i ? rays.get(next) : NULL;
        if ( along != NULL ) {
            next++;
            if ( !along->getInsideBefore()[solid] ) {
                tokens.add(_Token(NULL, along));
            }
        }
        if ( side->getFace() == NULL ) {
            tokens.add(_Token(side->getSpokes().get(i), NULL));
        }
        if ( along != NULL && along->getInsideBefore()[solid] ) {
            tokens.add(_Token(NULL, along));
        }
    }
    return tokens;
}

int Classifier::nextVertexId(int solid)
{
    return _PolyhedralBoundedSolidIdNamespace::nextVertexId(solids[solid],
        solids[1 - solid], idNamespace);
}

/**
Adds a vertex inside a face, as a ring of its own, and its only
half-edge to `tokens` ([MANT1988] Program 15.4, `makering`).
*/
_PolyhedralBoundedSolidVertex* Classifier::pointInsideFace(int solid,
    _SetOperationNeighborhood* side, ArrayList<_Token>& tokens)
{
    _PolyhedralBoundedSolidHalfEdge* he =
        side->getFace()->getBoundariesList().get(0)->getBoundaryStartHalfEdge();

    PolyhedralBoundedSolidEulerOperators::lmev(solids[solid], he, he,
        nextVertexId(solid), side->getPosition());
    he = he->previous();
    PolyhedralBoundedSolidEulerOperators::lkemr(solids[solid],
        he->mirrorHalfEdge(), he);
    tokens.add(_Token(he, NULL));
    return he->getStartingVertex();
}

int Classifier::indexOf(ArrayList<_Token>& tokens,
    _SetOperationCurveRay* ray)
{
    int i;

    for ( i = 0; i < tokens.size(); i++ ) {
        if ( tokens.get(i).ray == ray ) {
            return i;
        }
    }
    return -1;
}

/**
Separates with a null edge what is between the rays `first` and
`second` around a vertex from the rest, and replaces it in `tokens` by
the null edge. No other ray is between them.
@return the vertex that stays with the rest
*/
_PolyhedralBoundedSolidVertex* Classifier::separate(int solid,
    ArrayList<_Token>& tokens, _SetOperationCurveRay* first,
    _SetOperationCurveRay* second, _PolyhedralBoundedSolidVertex* center)
{
    ArrayList<_Token> rest;
    _PolyhedralBoundedSolidHalfEdge* firstInside = NULL;
    _PolyhedralBoundedSolidHalfEdge* firstOutside = NULL;
    _PolyhedralBoundedSolidHalfEdge* toRest;
    int n = tokens.size();
    int start = indexOf(tokens, first);
    BOOLEAN between = TRUE;
    int i;

    for ( i = 1; i < n; i++ ) {
        _Token token = tokens.get((start + i) % n);
        if ( token.ray == second ) {
            between = FALSE;
            continue;
        }
        if ( between ) {
            if ( firstInside == NULL ) {
                firstInside = token.halfEdge;
            }
            continue;
        }
        if ( firstOutside == NULL ) {
            firstOutside = token.halfEdge;
        }
        rest.add(token);
    }

    BOOLEAN isStrut = firstInside == NULL || firstOutside == NULL;
    _PolyhedralBoundedSolidHalfEdge* from =
        firstInside != NULL ? firstInside : firstOutside;
    _PolyhedralBoundedSolidHalfEdge* to =
        firstOutside != NULL ? firstOutside : firstInside;
    PolyhedralBoundedSolidEulerOperators::lmev(solids[solid], from, to,
        nextVertexId(solid), center->getPosition());
    toRest = to->previous();

    // `toRest` starts at the new vertex. The new vertex takes what is
    // between the rays, except when that is everything the vertex had:
    // then the new one stays alone with the rest.
    _PolyhedralBoundedSolidHalfEdge* fromRest = toRest->mirrorHalfEdge();
    if ( isStrut && firstInside != NULL ) {
        fromRest = toRest;
        toRest = fromRest->mirrorHalfEdge();
    }
    first->getEnd()[solid] = fromRest;
    second->getEnd()[solid] = toRest;
    ctx.getInsideByVertex().put(toRest->getStartingVertex(),
        first->getInsideAfter()[solid]);
    tokens.clear();
    tokens.add(_Token(fromRest, NULL));
    for ( i = 0; i < rest.size(); i++ ) {
        // A vertex without edges gives its half-edge to the null edge
        if ( rest.get(i).halfEdge != fromRest ) {
            tokens.add(rest.get(i));
        }
    }
    return fromRest->getStartingVertex();
}
