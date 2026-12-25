#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
GeometryWorkspaceTestWorker::GeometryWorkspaceTestWorker(const Sphere* value)
    : sphere(value), workspace(), success(TRUE) {}
void GeometryWorkspaceTestWorker::run()
{
    const Ray ray = Ray::fromAffine(Vector3Dd(-3,0,0), Vector3Dd(2,0,0));
    for (int i = 0; i < 500; i++) {
        workspace.clear();
        workspace.hitResult().resetForDistanceOnly();
        if (sphere->queryFirstHit(ray, RayCrossingQuery(0,4), &workspace.hitResult()) != RayFirstHitStatus::Hit ||
            workspace.hitResult().getHitDistance() != 1 ||
            sphere->classifyRay(ray, RayCrossingQuery(0,4), workspace.solidResult()) != RaySolidQueryStatus::Supported ||
            workspace.solidResult().getBoundaries().size() != 2 ||
            workspace.solidResult().getBoundaries().get(1).getT() != 2) {
            success = FALSE;
            return;
        }
    }
}
BOOLEAN GeometryWorkspaceTestWorker::passed() const { return success; }
const RaySolidBoundary* GeometryWorkspaceTestWorker::boundaryStorage()
{
    return ArrayListStorage<RaySolidBoundary>::data(workspace.solidResult().getBoundaries());
}
