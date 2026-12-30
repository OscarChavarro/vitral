#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#ifndef __TURBOC__
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#endif
#include "vsdk/toolkit/environment/geometry/geometricProcessing/SurfaceRayIntersection.h"

#ifndef __TURBOC__
/// BORROW: `geometryRef`: valid during the call; never deleted here.
static BOOLEAN rayIntersectsGeometryBounds(Geometry* geometryRef, const Ray& inRay)
{
    // Meshes with a prepared acceleration structure keep their bounds;
    // getMinMax() walks every vertex, on every ray.
    double prepared[6];
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    const TriangleMesh* meshRef = geometryRef->instanceOf(TriangleMesh::CLASS) ?
        (const TriangleMesh*)geometryRef : (const TriangleMesh*)NULL;
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    const TriangleMeshGroup* groupRef = geometryRef->instanceOf(TriangleMeshGroup::CLASS) ?
        (const TriangleMeshGroup*)geometryRef : (const TriangleMeshGroup*)NULL;
    const BOOLEAN usePrepared = (meshRef != 0 && meshRef->getPreparedMinMax(prepared)) ||
        (groupRef != 0 && groupRef->getPreparedMinMax(prepared));
    if (!usePrepared) {
        /// OWN: deleted in this block.
        double* minMax = geometryRef->getMinMax();
        for (int i = 0; i < 6; i++) prepared[i] = minMax[i];
        delete [] minMax;
    }
    Vector3Dd size(prepared[3]-prepared[0], prepared[4]-prepared[1], prepared[5]-prepared[2]);
    Vector3Dd center(
        (prepared[3]+prepared[0])/2,
        (prepared[4]+prepared[1])/2,
        (prepared[5]+prepared[2])/2
    );

    Box boundingVolume(size);
    Ray localRay(
        inRay.getOrigin().subtract(center),
        inRay.getDirection(),
        inRay.getT()
    );
    return boundingVolume.doIntersectionFirstHit(localRay, 0);
}
#endif

BOOLEAN SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef)
{
    return doIntersectionFirstHit(geometryRef, inRay, outHitRef, (RayQueryWorkspace*)NULL);
}

BOOLEAN SurfaceRayIntersection::testsBounds(const Geometry* geometryRef)
{
#ifndef __TURBOC__
    return geometryRef != NULL &&
        (geometryRef->instanceOf(TriangleMesh::CLASS) ||
         geometryRef->instanceOf(TriangleMeshGroup::CLASS) ||
         geometryRef->instanceOf(FunctionalExplicitSurface::CLASS));
#else
    // Turbo C++ skips the test of the box, that only saves time
    return FALSE;
#endif
}

BOOLEAN SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef,
    RayQueryWorkspace* workspaceRef)
{
    return doIntersectionFirstHit(geometryRef, testsBounds(geometryRef), inRay, outHitRef, workspaceRef);
}

BOOLEAN SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, BOOLEAN withBoundsTest, const Ray& inRay,
    RayHit* outHitRef, RayQueryWorkspace* workspaceRef)
{
    if ( geometryRef == 0 || (withBoundsTest && !rayIntersectsGeometryBounds(geometryRef, inRay)) ) {
        return FALSE;
    }
    return geometryRef->doIntersectionFirstHit(inRay, outHitRef, workspaceRef);
}
