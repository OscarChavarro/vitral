#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/RayQueryWorkspace.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRangeRayTest.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SceneRayQuery.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"

// C++ port note: file scope statics instead of an unnamed namespace. The type
// of the primitives of a run is a parameter instead of a template argument:
// legacy compilers have neither member templates nor explicit arguments of
// function templates

/**
Ray test of a primitive of a known type: only the bodies without a table are
asked themselves.
*/
static inline BOOLEAN hitBody(int type, const PreparedSimpleScene& scene, int primitive, const Ray& ray,
    RayHit* candidateHit, RayQueryWorkspace* workspace, double& t)
{
    if ( type == PreparedSimpleScene::SPHERE ) {
        return scene.hitSphere(primitive, ray, t);
    }
    candidateHit->resetForDistanceOnly();
    if ( !scene.getBody(primitive)->doIntersectionFirstHit(ray, candidateHit, workspace) ) {
        return FALSE;
    }
    t = candidateHit->getHitDistance();
    return TRUE;
}

/**
The primitives of a run of one type, in order.
@param test has `BOOLEAN testPrimitive(int type, int, double, double, double*)`
*/
template <class TEST>
static BOOLEAN testRun(int type, const PreparedScene& scene, TEST& test, int first, int end, double minimumT,
    double& inOutBestT, BOOLEAN anyHit, int& position)
{
    BOOLEAN found = FALSE;
    for ( int i = first; i < end; i++ ) {
        double hitT;
        if ( test.testPrimitive(type, scene.getPrimitiveAt(i), minimumT, inOutBestT, &hitT) ) {
            found = TRUE;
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
static BOOLEAN testRuns(const PreparedSimpleScene& bodies, TEST& test, int first, int count, double minimumT,
    double& inOutBestT, BOOLEAN anyHit, int& position)
{
    const PreparedScene& scene = bodies.getScene();
    const int end = first + count;
    BOOLEAN found = FALSE;
    for ( int i = first; i < end && !(anyHit && found); ) {
        const int runEnd = scene.getRunEnd(i) < end ? scene.getRunEnd(i) : end;
        if ( testRun(scene.getType(scene.getPrimitiveAt(i)), scene, test, i, runEnd, minimumT, inOutBestT, anyHit,
                 position) ) {
            found = TRUE;
        }
        i = runEnd;
    }
    return found;
}

/**
Nearest body: of several at the same distance, the first one of the scene
*/
class _ClosestBodyTest : public PrimitiveRangeRayTest {
  private:
    const PreparedSimpleScene& scene;
    const Ray& ray;
    RayHit* candidateHit;
    RayQueryWorkspace* workspace;

  public:
    int body;
    int meshIndex;
    int triangleIndex;

    _ClosestBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHit,
        RayQueryWorkspace* inWorkspace) :
        scene(inScene), ray(inRay), candidateHit(inCandidateHit), workspace(inWorkspace),
        body(-1), meshIndex(-1), triangleIndex(-1)
    {
    }

    virtual BOOLEAN testRange(int first, int count, double minimumT, double& inOutBestT, BOOLEAN anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    BOOLEAN testPrimitive(int type, int primitive, double minimumT, double maximumT, double* hitT)
    {
        workspace->getStatistics().recordObjectIntersectionTest();
        double t;
        if ( !hitBody(type, scene, primitive, ray, candidateHit, workspace, t) ) {
            return FALSE;
        }
        if ( !(t > minimumT) || !(t < maximumT || (t == maximumT && primitive < body)) ) {
            return FALSE;
        }
        body = primitive;
        const BOOLEAN isBody = type == PreparedSimpleScene::BODY;
        meshIndex = isBody ? candidateHit->getMeshIndex() : -1;
        triangleIndex = isBody ? candidateHit->getTriangleIndex() : -1;
        *hitT = t;
        return TRUE;
    }
};

/**
Accepts the first opaque body, and accumulates the transmission coefficients
of the other ones
*/
class _OpaqueBodyTest : public PrimitiveRangeRayTest {
  private:
    const PreparedSimpleScene& scene;
    const Ray& ray;
    RayHit* candidateHit;
    RayQueryWorkspace* workspace;
    BOOLEAN recordStatistics;

  public:
    double factor;

    _OpaqueBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHit,
        RayQueryWorkspace* inWorkspace, BOOLEAN inRecordStatistics) :
        scene(inScene), ray(inRay), candidateHit(inCandidateHit), workspace(inWorkspace),
        recordStatistics(inRecordStatistics), factor(1.0)
    {
    }

    virtual BOOLEAN testRange(int first, int count, double minimumT, double& inOutBestT, BOOLEAN anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    BOOLEAN testPrimitive(int type, int primitive, double minimumT, double maximumT, double* hitT)
    {
        if ( recordStatistics ) {
            workspace->getStatistics().recordShadowRay();
        }
        double t;
        if ( !hitBody(type, scene, primitive, ray, candidateHit, workspace, t) ) {
            return FALSE;
        }
        if ( t <= minimumT || t >= maximumT ) {
            return FALSE;
        }
        const SimpleMaterial* material = scene.getBodyAppearance(primitive).getMaterial();
        const double kt = material != 0 ? material->getRefractionCoefficient() : 0.0;
        if ( kt <= 0.0 ) {
            factor = 0.0;
            *hitT = t;
            return TRUE;
        }
        factor *= kt;
        return FALSE;
    }
};

/**
@return true if the body has finite bounds, copied to `box`
*/
static BOOLEAN finiteBounds(const SimpleBody* body, double* box)
{
    GeometryBounds bounds;
    body->getWorldBounds(bounds);
    if ( bounds.getKind() != GeometryBounds::Kind::Finite ) {
        return FALSE;
    }
    box[0] = bounds.getMinimum().x(); box[1] = bounds.getMinimum().y(); box[2] = bounds.getMinimum().z();
    box[3] = bounds.getMaximum().x(); box[4] = bounds.getMaximum().y(); box[5] = bounds.getMaximum().z();
    return TRUE;
}

PreparedSimpleScene::PreparedSimpleScene(const ArrayList<SimpleBody*>& inBodies, SceneIndexMethod::Value indexMethod) :
    scene(), bodies(), bodyVersions(), appearances(), spheres()
{
    memset(isolationBefore, 0, sizeof(isolationBefore));
    memset(isolationAfter, 0, sizeof(isolationAfter));
    // Only the bodies that exist are primitives; a list may have null entries
    for ( long int i = 0; i < inBodies.size(); i++ ) {
        SimpleBody* body = inBodies.get(i);
        if ( body == 0 ) {
            continue;
        }
        double box[6];
        const BOOLEAN hasBox = indexMethod != SceneIndexMethod::BRUTE_FORCE && finiteBounds(body, box);
        double sphere[4] = {0, 0, 0, 0};
        const int type = body->queryTranslatedSphere(sphere) ? SPHERE : BODY;
        int j;
        for ( j = 0; j < 4; j++ ) {
            spheres.add(sphere[j]);
        }
        scene.addPrimitive(type, hasBox ? box : (const double*)NULL, (int)appearances.size());
        bodies.add(body);
        bodyVersions.add(body->getModificationVersion());
        for ( j = 0; j < body->getNumberOfAppearances(); j++ ) {
            appearances.add(body->getAppearance(j));
        }
    }
    scene.buildIndex(indexMethod);
}

BOOLEAN PreparedSimpleScene::hitSphere(int body, const Ray& ray, double& t) const
{
    const double* sphere = &spheres.get(4L * body);
    double farT;
    return Sphere::intersectionRoots(ray.getOrigin().subtract(Vector3Dd(sphere[0], sphere[1], sphere[2])),
        ray.getDirection(), sphere[3], RayCrossingQuery(0, Double::POSITIVE_INFINITY), t, farT) != 0;
}

BOOLEAN PreparedSimpleScene::isUpToDate(const ArrayList<SimpleBody*>& currentBodies) const
{
    long int n = 0;
    for ( long int i = 0; i < currentBodies.size(); i++ ) {
        const SimpleBody* body = currentBodies.get(i);
        if ( body == 0 ) {
            continue;
        }
        if ( n >= bodies.size() || bodies.get(n) != body || bodyVersions.get(n) != body->getModificationVersion() ) {
            return FALSE;
        }
        // An edited radius does not change the version of the body
        double sphere[4];
        if ( scene.getType((int)n) == SPHERE &&
             (!body->queryTranslatedSphere(sphere) || sphere[3] != spheres.get(4 * n + 3)) ) {
            return FALSE;
        }
        n++;
    }
    return n == bodies.size();
}

BOOLEAN PreparedSimpleScene::closestHit(const Ray& ray, double minimumDistance, RayHit* outHit, RayHit* candidateHit,
    RayQueryWorkspace* workspace) const
{
    candidateHit->setStoreRay(FALSE);
    workspace->getStatistics().recordSceneTraversal();
    _ClosestBodyTest test(*this, ray, candidateHit, workspace);
    const SpatialQueryResult result = SceneRayQuery::closestHitInRanges(scene, ray, minimumDistance, 1e308, test,
        workspace->getSpatialIndex());
    if ( !result.hasHit() ) {
        return FALSE;
    }
    outHit->resetForDistanceOnly();
    outHit->setHitDistance(result.getParameter());
    outHit->setInstanceIndex(test.body);
    outHit->setMeshIndex(test.meshIndex);
    outHit->setTriangleIndex(test.triangleIndex);
    return TRUE;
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
    RayHit* candidateHit, RayQueryWorkspace* workspace, BOOLEAN recordStatistics) const
{
    candidateHit->setStoreRay(FALSE);
    _OpaqueBodyTest test(*this, ray, candidateHit, workspace, recordStatistics);
    SceneRayQuery::anyHitInRanges(scene, ray, minimumDistance, maximumDistance, test, workspace->getSpatialIndex());
    return test.factor;
}
