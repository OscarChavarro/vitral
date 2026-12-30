//= References:                                                             =
//= [MANT1986] Mantyla Martti. "Boolean Operations of 2-Manifolds through   =
//=     Vertex Neighborhood Classification". ACM Transactions on Graphics,  =
//=     Vol. 5, No. 1, January 1986, pp. 1-29.                              =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidOperationFailedException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

_SetOperationNeighborhood::_SetOperationNeighborhood(
    _PolyhedralBoundedSolidVertex* vertexRef, FaceNormals& faceNormals)
    : position(vertexRef->getPosition()), faceRef(NULL)
{
    /// BORROW: result of `_PolyhedralBoundedSolidHalfEdge::next`, result of
    /// `_PolyhedralBoundedSolidVertex::getEmanatingHalfEdge`; valid in this function; never deleted
    /// here.
    _PolyhedralBoundedSolidHalfEdge* heRef = vertexRef->getEmanatingHalfEdge();
    int i;

    do {
        spokes.add(heRef);
        spokeVectors.add(vectorOf(heRef));
        normals.add(unitNormal(heRef->getParentLoop()->getParentFace(), faceNormals));
        heRef = heRef->mirrorHalfEdge()->next();
    } while ( heRef != vertexRef->getEmanatingHalfEdge() );

    for ( i = 0; i < spokes.size(); i++ ) {
        Vector3Dd own = onPlane(spokeVectors.get(i), normals.get(i));
        Vector3Dd previous = spokeVectors.get(previousSpoke(i));
        references.add(own);
        double angle = angleFrom(own, normals.get(i), previous);
        angles.add(angle > 0.0 ? angle : 2.0 * M_PI);
    }
}

_SetOperationNeighborhood::_SetOperationNeighborhood(
    _PolyhedralBoundedSolidFace* faceRef, const Vector3Dd& position,
    FaceNormals& faceNormals)
    : position(position), faceRef(faceRef)
{
    Vector3Dd normal = unitNormal(faceRef, faceNormals);
    Vector3Dd axis(0, 1, 0);

    if ( fabs(normal.x()) < 0.7 ) {
        axis = Vector3Dd(1, 0, 0);
    }
    normals.add(normal);
    references.add(onPlane(axis, normal));
    angles.add(2.0 * M_PI);
}

Vector3Dd _SetOperationNeighborhood::vectorOf(
    _PolyhedralBoundedSolidHalfEdge* heRef)
{
    return heRef->next()->getStartingVertex()->getPosition().subtract(
        heRef->getStartingVertex()->getPosition());
}

Vector3Dd _SetOperationNeighborhood::unitNormal(
    _PolyhedralBoundedSolidFace* faceRef, FaceNormals& faceNormals)
{
    /// BORROW: result of `HashMap::get`; valid in this function; never deleted here.
    const Vector3Dd* knownRef = faceNormals.get(faceRef);

    if ( knownRef != NULL ) {
        return *knownRef;
    }
    if ( !faceRef->hasContainingPlane() ) {
        String message =
            String("Boolean operation found face ") +
            Cpp98Support::toString(faceRef->getId()) +
            " without a plane at a contact point";
        throw SolidOperationFailedException(message);
    }
    Vector3Dd normal = faceRef->containingPlaneNormal().normalized();
    faceNormals.put(faceRef, normal);
    return normal;
}

Vector3Dd _SetOperationNeighborhood::onPlane(const Vector3Dd& v,
    const Vector3Dd& normal)
{
    return v.subtract(normal.multiply(v.dotProduct(normal))).normalized();
}

/** Counterclockwise angle about `normal`, in [0, 2 pi). */
double _SetOperationNeighborhood::angleFrom(const Vector3Dd& reference,
    const Vector3Dd& normal, const Vector3Dd& v)
{
    double angle = atan2(
        normal.crossProduct(reference).dotProduct(v),
        reference.dotProduct(v));

    return angle < 0.0 ? angle + 2.0 * M_PI : angle;
}

int _SetOperationNeighborhood::numberOfSectors() const
{
    return (int)normals.size();
}

int _SetOperationNeighborhood::previousSpoke(int i) const
{
    return i == 0 ? (int)spokes.size() - 1 : i - 1;
}

int _SetOperationNeighborhood::nextSector(int i) const
{
    return i == normals.size() - 1 ? 0 : i + 1;
}

_PolyhedralBoundedSolidFace* _SetOperationNeighborhood::faceOfSector(
    int i) const
{
    return faceRef != NULL ? faceRef : spokes.get(i)->getParentLoop()->getParentFace();
}

_PolyhedralBoundedSolidVertex* _SetOperationNeighborhood::spokeEnd(
    int i) const
{
    return spokes.get(i)->next()->getStartingVertex();
}

double _SetOperationNeighborhood::angleOfSector(int sector) const
{
    return angles.get(sector);
}

double _SetOperationNeighborhood::angleInSector(int sector,
    const Vector3Dd& direction) const
{
    return angleFrom(references.get(sector), normals.get(sector), direction);
}

BOOLEAN _SetOperationNeighborhood::sectorContains(int sector,
    const Vector3Dd& direction) const
{
    double angle = angleInSector(sector, direction);

    return faceRef != NULL || (angle > 0.0 && angle < angles.get(sector));
}

Vector3Dd _SetOperationNeighborhood::directionInSector(int sector,
    double fraction) const
{
    Vector3Dd u = references.get(sector);
    Vector3Dd v = normals.get(sector).crossProduct(u);
    double angle = fraction * angles.get(sector);

    return u.multiply(cos(angle)).add(v.multiply(sin(angle)));
}

BOOLEAN _SetOperationNeighborhood::pointsInside(const Vector3Dd& direction) const
{
    int i;
    int j;

    if ( faceRef != NULL ) {
        return direction.dotProduct(normals.get(0)) < 0.0;
    }
    double bestMargin = -1.0;
    BOOLEAN inside = FALSE;
    for ( i = 0; i < normals.size(); i++ ) {
        Vector3Dd target = directionInSector(i, 0.4142);
        Vector3Dd arc = direction.crossProduct(target);
        if ( arc.length() < 1.0e-6 ) {
            continue;
        }
        arc = arc.normalized();
        double nearest = angleFrom(direction, arc, target);
        double margin = fabs(direction.dotProduct(normals.get(i)));
        BOOLEAN answer = direction.dotProduct(normals.get(i)) < 0.0;
        for ( j = 0; j < normals.size(); j++ ) {
            Vector3Dd hit = arc.crossProduct(normals.get(j));
            if ( j == i || hit.length() < 1.0e-9 ) {
                continue;
            }
            hit = hit.normalized();
            double t = angleFrom(direction, arc, hit);
            if ( t > M_PI ) {
                hit = hit.multiply(-1.0);
                t = t - M_PI;
            }
            if ( t >= nearest || !sectorContains(j, hit) ) {
                continue;
            }
            nearest = t;
            margin = fabs(direction.dotProduct(normals.get(j)));
            double toSpokes = distanceToSpokes(hit);
            if ( toSpokes < margin ) {
                margin = toSpokes;
            }
            answer = direction.dotProduct(normals.get(j)) < 0.0;
        }
        if ( margin > bestMargin ) {
            bestMargin = margin;
            inside = answer;
        }
    }
    return inside;
}

double _SetOperationNeighborhood::distanceToSpokes(
    const Vector3Dd& direction) const
{
    double best = 2.0;
    int i;

    for ( i = 0; i < spokeVectors.size(); i++ ) {
        double distance = direction.distance(
            spokeVectors.get(i).normalized());
        if ( distance < best ) {
            best = distance;
        }
    }
    return best;
}
