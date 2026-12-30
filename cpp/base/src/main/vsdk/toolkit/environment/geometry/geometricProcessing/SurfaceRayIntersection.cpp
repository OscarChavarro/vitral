#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/SurfaceRayIntersection.h"
/// BORROW: `geometryRef`: valid during the call; never deleted here.
static bool rayIntersectsGeometryBounds(Geometry* geometryRef, const Ray& inRay)
{
    // Meshes with a prepared acceleration structure keep their bounds;
    // getMinMax() walks every vertex, on every ray.
    double prepared[6];
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    const TriangleMesh* meshRef = dynamic_cast<const TriangleMesh*>(geometryRef);
    /// BORROW: parameter `geometryRef`; valid in this function; never deleted here.
    const TriangleMeshGroup* groupRef = dynamic_cast<const TriangleMeshGroup*>(geometryRef);
    const bool usePrepared = (meshRef != 0 && meshRef->getPreparedMinMax(prepared)) ||
        (groupRef != 0 && groupRef->getPreparedMinMax(prepared));
    if (!usePrepared) {
        /// OWN: deleted in this block.
        double* minMax = geometryRef->getMinMax();
        for (int i = 0; i < 6; i++) prepared[i] = minMax[i];
        delete [] minMax;
    }
    const double (&mm)[6] = prepared;
    Vector3Dd size(mm[3]-mm[0], mm[4]-mm[1], mm[5]-mm[2]);
    Vector3Dd center(
        (mm[3]+mm[0])/2,
        (mm[4]+mm[1])/2,
        (mm[5]+mm[2])/2
    );

    Box boundingVolume(size);
    Ray localRay(
        inRay.getOrigin().subtract(center),
        inRay.getDirection(),
        inRay.getT()
    );
    return boundingVolume.doIntersectionFirstHit(localRay, 0);
}

bool SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef)
{
    return doIntersectionFirstHit(geometryRef, inRay, outHitRef, nullptr);
}

bool SurfaceRayIntersection::testsBounds(const Geometry* geometryRef)
{
    return dynamic_cast<const TriangleMesh*>(geometryRef) != 0 ||
        dynamic_cast<const TriangleMeshGroup*>(geometryRef) != 0 ||
        dynamic_cast<const FunctionalExplicitSurface*>(geometryRef) != 0;
}

bool SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, const Ray& inRay, RayHit* outHitRef,
    RayQueryWorkspace* workspaceRef)
{
    return doIntersectionFirstHit(geometryRef, testsBounds(geometryRef), inRay, outHitRef, workspaceRef);
}

bool SurfaceRayIntersection::doIntersectionFirstHit(Geometry* geometryRef, bool withBoundsTest, const Ray& inRay,
    RayHit* outHitRef, RayQueryWorkspace* workspaceRef)
{
    if ( geometryRef == 0 || (withBoundsTest && !rayIntersectsGeometryBounds(geometryRef, inRay)) ) {
        return false;
    }
    return geometryRef->doIntersectionFirstHit(inRay, outHitRef, workspaceRef);
}
