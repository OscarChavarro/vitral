#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SceneRayQuery.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

namespace {

/**
Ray test of a primitive of a known type: only the bodies without a table are
asked themselves.
*/
template <int TYPE>
inline bool hitBody(const PreparedSimpleScene& scene, int primitive, const Ray& ray, RayHit* candidateHit,
    RayQueryWorkspace* workspace, double& t)
{
    if ( TYPE == PreparedSimpleScene::SPHERE ) {
        return scene.hitSphere(primitive, ray, t);
    }
    candidateHit->resetForDistanceOnly();
    if ( !scene.getBody(primitive)->doIntersectionFirstHit(ray, candidateHit, workspace) ) {
        return false;
    }
    t = candidateHit->getHitDistance();
    return true;
}

/**
The primitives of a run of one type, in order.
@param test has `template <int TYPE> bool testPrimitive(int, double, double, double*)`
*/
template <int TYPE, class TEST>
inline bool testRun(const PreparedScene& scene, TEST& test, int first, int end, double minimumT, double& inOutBestT,
    bool anyHit, int& position)
{
    bool found = false;
    for ( int i = first; i < end; i++ ) {
        double hitT;
        if ( test.template testPrimitive<TYPE>(scene.getPrimitiveAt(i), minimumT, inOutBestT, &hitT) ) {
            found = true;
            inOutBestT = hitT;
            position = i;
            if ( anyHit ) {
                break;
            }
        }
    }
    return found;
}

/** The range test of the bodies: one switch per run of bodies of the same type */
template <class TEST>
inline bool testRuns(const PreparedSimpleScene& bodies, TEST& test, int first, int count, double minimumT,
    double& inOutBestT, bool anyHit, int& position)
{
    const PreparedScene& scene = bodies.getScene();
    const int end = first + count;
    bool found = false;
    for ( int i = first; i < end && !(anyHit && found); ) {
        const int runEnd = scene.getRunEnd(i) < end ? scene.getRunEnd(i) : end;
        switch ( scene.getType(scene.getPrimitiveAt(i)) ) {
            case PreparedSimpleScene::SPHERE:
                found |= testRun<PreparedSimpleScene::SPHERE>(scene, test, i, runEnd, minimumT, inOutBestT, anyHit,
                    position);
                break;
            default:
                found |= testRun<PreparedSimpleScene::BODY>(scene, test, i, runEnd, minimumT, inOutBestT, anyHit,
                    position);
                break;
        }
        i = runEnd;
    }
    return found;
}

/**
Nearest body: of several at the same distance, the first one of the scene
*/
class ClosestBodyTest final {
  private:
    const PreparedSimpleScene& scene;
    const Ray& ray;
    RayHit* candidateHit;
    RayQueryWorkspace* workspace;

  public:
    int body;
    int meshIndex;
    int triangleIndex;

    ClosestBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHit,
        RayQueryWorkspace* inWorkspace) :
        scene(inScene), ray(inRay), candidateHit(inCandidateHit), workspace(inWorkspace),
        body(-1), meshIndex(-1), triangleIndex(-1)
    {
    }

    bool testRange(int first, int count, double minimumT, double& inOutBestT, bool anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    template <int TYPE>
    bool testPrimitive(int primitive, double minimumT, double maximumT, double* hitT)
    {
        workspace->getStatistics().recordObjectIntersectionTest();
        double t;
        if ( !hitBody<TYPE>(scene, primitive, ray, candidateHit, workspace, t) ) {
            return false;
        }
        if ( !(t > minimumT) || !(t < maximumT || (t == maximumT && primitive < body)) ) {
            return false;
        }
        body = primitive;
        const bool isBody = TYPE == PreparedSimpleScene::BODY;
        meshIndex = isBody ? candidateHit->getMeshIndex() : -1;
        triangleIndex = isBody ? candidateHit->getTriangleIndex() : -1;
        *hitT = t;
        return true;
    }
};

/**
Accepts the first opaque body, and accumulates the transmission coefficients
of the other ones
*/
class OpaqueBodyTest final {
  private:
    const PreparedSimpleScene& scene;
    const Ray& ray;
    RayHit* candidateHit;
    RayQueryWorkspace* workspace;
    bool recordStatistics;

  public:
    double factor;

    OpaqueBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHit,
        RayQueryWorkspace* inWorkspace, bool inRecordStatistics) :
        scene(inScene), ray(inRay), candidateHit(inCandidateHit), workspace(inWorkspace),
        recordStatistics(inRecordStatistics), factor(1.0)
    {
    }

    bool testRange(int first, int count, double minimumT, double& inOutBestT, bool anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    template <int TYPE>
    bool testPrimitive(int primitive, double minimumT, double maximumT, double* hitT)
    {
        if ( recordStatistics ) {
            workspace->getStatistics().recordShadowRay();
        }
        double t;
        if ( !hitBody<TYPE>(scene, primitive, ray, candidateHit, workspace, t) ) {
            return false;
        }
        if ( t <= minimumT || t >= maximumT ) {
            return false;
        }
        const SimpleMaterial* material = scene.getBodyAppearance(primitive).getMaterial();
        const double kt = material != 0 ? material->getRefractionCoefficient() : 0.0;
        if ( kt <= 0.0 ) {
            factor = 0.0;
            *hitT = t;
            return true;
        }
        factor *= kt;
        return false;
    }
};

/**
@return true if the body has finite bounds, copied to `box`
*/
bool finiteBounds(const SimpleBody* body, double* box)
{
    GeometryBounds bounds;
    body->getWorldBounds(bounds);
    if ( bounds.getKind() != GeometryBounds::Kind::Finite ) {
        return false;
    }
    box[0] = bounds.getMinimum().x(); box[1] = bounds.getMinimum().y(); box[2] = bounds.getMinimum().z();
    box[3] = bounds.getMaximum().x(); box[4] = bounds.getMaximum().y(); box[5] = bounds.getMaximum().z();
    return true;
}

}

PreparedSimpleScene::PreparedSimpleScene(const java::ArrayList<SimpleBody*>& inBodies, SceneIndexMethod indexMethod) :
    isolationBefore(), isolationAfter()
{
    // Only the bodies that exist are primitives; a list may have null entries
    for ( long int i = 0; i < inBodies.size(); i++ ) {
        SimpleBody* body = inBodies.get(i);
        if ( body == 0 ) {
            continue;
        }
        double box[6];
        const bool hasBox = indexMethod != SceneIndexMethod::BRUTE_FORCE && finiteBounds(body, box);
        double sphere[4] = {0, 0, 0, 0};
        const int type = body->queryTranslatedSphere(sphere) ? SPHERE : BODY;
        for ( int j = 0; j < 4; j++ ) {
            spheres.add(sphere[j]);
        }
        scene.addPrimitive(type, hasBox ? box : 0, (int)appearances.size());
        bodies.add(body);
        bodyVersions.add(body->getModificationVersion());
        for ( int j = 0; j < body->getNumberOfAppearances(); j++ ) {
            appearances.add(body->getAppearance(j));
        }
    }
    scene.buildIndex(indexMethod);
}

bool PreparedSimpleScene::hitSphere(int body, const Ray& ray, double& t) const
{
    const double* sphere = &spheres.get(4L * body);
    double farT;
    return Sphere::intersectionRoots(ray.getOrigin().subtract(Vector3Dd(sphere[0], sphere[1], sphere[2])),
        ray.getDirection(), sphere[3], RayCrossingQuery(0, java::Double::POSITIVE_INFINITY), t, farT) != 0;
}

bool PreparedSimpleScene::isUpToDate(const java::ArrayList<SimpleBody*>& currentBodies) const
{
    long int n = 0;
    for ( long int i = 0; i < currentBodies.size(); i++ ) {
        const SimpleBody* body = currentBodies.get(i);
        if ( body == 0 ) {
            continue;
        }
        if ( n >= bodies.size() || bodies.get(n) != body || bodyVersions.get(n) != body->getModificationVersion() ) {
            return false;
        }
        // An edited radius does not change the version of the body
        double sphere[4];
        if ( scene.getType((int)n) == SPHERE &&
             (!body->queryTranslatedSphere(sphere) || sphere[3] != spheres.get(4 * n + 3)) ) {
            return false;
        }
        n++;
    }
    return n == bodies.size();
}

bool PreparedSimpleScene::closestHit(const Ray& ray, double minimumDistance, RayHit* outHit, RayHit* candidateHit,
    RayQueryWorkspace* workspace) const
{
    candidateHit->setStoreRay(false);
    workspace->getStatistics().recordSceneTraversal();
    ClosestBodyTest test(*this, ray, candidateHit, workspace);
    const SpatialQueryResult result = SceneRayQuery::closestHitInRanges(scene, ray, minimumDistance, 1e308, test,
        workspace->getSpatialIndex());
    if ( !result.hasHit() ) {
        return false;
    }
    outHit->resetForDistanceOnly();
    outHit->setHitDistance(result.getParameter());
    outHit->setInstanceIndex(test.body);
    outHit->setMeshIndex(test.meshIndex);
    outHit->setTriangleIndex(test.triangleIndex);
    return true;
}

void PreparedSimpleScene::resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask,
    RayHit* outHit) const
{
    const int body = firstHit.getInstanceIndex();
    outHit->reset(detailMask);
    outHit->setRay(hitRay);
    // The primitive of the first-hit query, so the geometry need not search it again
    outHit->setMeshIndex(firstHit.getMeshIndex());
    outHit->setTriangleIndex(firstHit.getTriangleIndex());
    if ( detailMask != RayHit::DETAIL_NONE ) {
        bodies.get(body)->doExtraInformation(hitRay, hitRay.getT(), outHit);
        outHit->setRay(hitRay);
    }
    outHit->setInstanceIndex(body);
    // The body counts its material indices from 0
    const int bodyMaterial = outHit->getMaterialIndex() > 0 ? outHit->getMaterialIndex() : 0;
    outHit->setMaterialIndex(scene.getFirstMaterialIndex(body) + bodyMaterial);
}

double PreparedSimpleScene::transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
    RayHit* candidateHit, RayQueryWorkspace* workspace, bool recordStatistics) const
{
    candidateHit->setStoreRay(false);
    OpaqueBodyTest test(*this, ray, candidateHit, workspace, recordStatistics);
    SceneRayQuery::anyHitInRanges(scene, ray, minimumDistance, maximumDistance, test, workspace->getSpatialIndex());
    return test.factor;
}
