//= References:                                                             =
//= [MANT1988] Mantyla Martti. "An Introduction To Solid Modeling",         =
//=     Computer Science Press, 1988.                                       =

#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"

typedef _PolyhedralBoundedSolidSetOperandAligner Aligner;

/** Width of the band, in tolerances, on each side of a plane. */
#define BAND_IN_TOLERANCES 2.0

/** Distances below this fraction of the tolerance are already zero. */
#define ALREADY_ALIGNED 1.0e-6

_PolyhedralBoundedSolidSetOperandAligner::_PolyhedralBoundedSolidSetOperandAligner()
{
}

BOOLEAN Aligner::align(PolyhedralBoundedSolid* solidARef,
    PolyhedralBoundedSolid* solidBRef, Vector3Dd& outDisplacement)
{
    PolyhedralBoundedSolidNumericPolicy::ToleranceContext context =
        PolyhedralBoundedSolidNumericPolicy::forSolids(solidARef, solidBRef);
    double tolerance = context.bigEpsilon();
    double band = BAND_IN_TOLERANCES * tolerance;
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> facesA;
    ArrayList<PolyhedralBoundedSolidFaceGeometry*> facesB;
    ArrayList<Vector3Dd> basis;
    Vector3Dd displacement(0, 0, 0);
    BOOLEAN found = FALSE;
    BOOLEAN conflict = FALSE;
    long i;
    long j;
    long k;

    PolyhedralBoundedSolidFaceGeometry::of(solidARef, facesA);
    PolyhedralBoundedSolidFaceGeometry::of(solidBRef, facesB);
    for ( i = 0; i < facesA.size() && !conflict; i++ ) {
        /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
        /// function; never deleted here.
        InfinitePlane* planeARef = facesA.get(i)->getPlane();
        Vector3Dd pointA;
        if ( planeARef == 0 ||
             !firstVertex(solidARef->getPolygonsList().get(i), pointA) ) {
            continue;
        }
        Vector3Dd normalA = unit(planeARef->getNormal());
        for ( j = 0; j < facesB.size(); j++ ) {
            /// BORROW: result of `PolyhedralBoundedSolidFaceGeometry::getPlane`; valid in this
            /// function; never deleted here.
            InfinitePlane* planeBRef = facesB.get(j)->getPlane();
            Vector3Dd pointB;
            if ( planeBRef == 0 ||
                 !firstVertex(solidBRef->getPolygonsList().get(j), pointB) ||
                 facesA.get(i)->boxSeparatedFrom(facesB.get(j), band) ) {
                continue;
            }
            Vector3Dd normalB = unit(planeBRef->getNormal());
            if ( normalA.crossProduct(normalB).length() >
                 context.unitVectorTolerance() ) {
                continue;
            }
            double distance =
                pointB.subtract(pointA).dotProduct(normalA);
            if ( fabs(distance) > band ||
                 fabs(distance) <= ALREADY_ALIGNED * tolerance ) {
                continue;
            }
            // Wanted: normalA . displacement = -distance. Each new
            // direction is taken perpendicular to the ones already
            // used, so that the earlier pairs stay aligned.
            double residual = -distance -
                normalA.dotProduct(displacement);
            Vector3Dd free = normalA;
            for ( k = 0; k < basis.size(); k++ ) {
                free = free.subtract(basis.get(k).multiply(
                    free.dotProduct(basis.get(k))));
            }
            if ( free.length() <= context.unitVectorTolerance() ) {
                if ( fabs(residual) > ALREADY_ALIGNED * tolerance ) {
                    // Two pairs along one direction at different
                    // distances: no translation serves both.
                    conflict = TRUE;
                    break;
                }
                continue;
            }
            displacement = displacement.add(free.multiply(
                residual / normalA.dotProduct(free)));
            basis.add(unit(free));
            found = TRUE;
        }
    }
    PolyhedralBoundedSolidFaceGeometry::dispose(facesA);
    PolyhedralBoundedSolidFaceGeometry::dispose(facesB);
    if ( conflict || !found ) {
        return FALSE;
    }
    for ( i = 0; i < solidBRef->getVerticesList().size(); i++ ) {
        /// BORROW: result of `CircularArrayList::get`; valid in this function; never deleted here.
        _PolyhedralBoundedSolidVertex* vertexRef =
            solidBRef->getVerticesList().get(i);
        vertexRef->setPosition(vertexRef->getPosition().add(displacement));
    }
    outDisplacement = displacement;
    return TRUE;
}

/** C++ port note: Java returns null instead of FALSE. */
BOOLEAN Aligner::firstVertex(_PolyhedralBoundedSolidFace* faceRef,
    Vector3Dd& out)
{
    if ( faceRef->getBoundariesList().size() < 1 ||
         faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge() == 0 ) {
        return FALSE;
    }
    out = faceRef->getBoundariesList().get(0)->getBoundaryStartHalfEdge()
        ->getStartingVertex()->getPosition();
    return TRUE;
}

Vector3Dd Aligner::unit(const Vector3Dd& vector)
{
    double length = vector.length();

    if ( length > 0.0 ) {
        return vector.multiply(1.0 / length);
    }
    return vector;
}
