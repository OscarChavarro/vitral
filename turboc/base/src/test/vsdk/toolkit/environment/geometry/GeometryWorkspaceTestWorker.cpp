#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
<<<<<<< Updated upstream:turboc/base/src/test/vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.cpp
#include "vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.h"
=======
#include "GeometryWorkspaceTestWorker.h"
>>>>>>> Stashed changes:turboc/base/src/test/GeometryWorkspaceTestWorker.cpp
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
            workspace.solidResult().boundaries.size() != 2 ||
            workspace.solidResult().boundaries.get(1).t != 2) {
            success = FALSE;
            return;
        }
    }
}
BOOLEAN GeometryWorkspaceTestWorker::passed() const { return success; }
const RaySolidBoundary* GeometryWorkspaceTestWorker::boundaryStorage()
{
    return ArrayListStorage<RaySolidBoundary>::data(workspace.solidResult().boundaries);
}
