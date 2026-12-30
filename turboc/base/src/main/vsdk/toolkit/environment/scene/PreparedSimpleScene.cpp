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
/// BORROW: `candidateHitRef`: valid during the call; never deleted here.
/// BORROW: `workspaceRef`: storage of the calling thread; valid during this call; never deleted
/// here.
static inline BOOLEAN hitBody(int type, const PreparedSimpleScene& scene, int primitive, const Ray& ray,
    RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, double& t)
{
    if ( type == PreparedSimpleScene::SPHERE ) {
        return scene.hitSphere(primitive, ray, t);
    }
    candidateHitRef->resetForDistanceOnly();
    if ( !scene.getBody(primitive)->doIntersectionFirstHit(ray, candidateHitRef, workspaceRef) ) {
        return FALSE;
    }
    t = candidateHitRef->getHitDistance();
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
    /// BORROW: prepared scene of the caller; valid during the query; never deleted here.
    const PreparedSimpleScene& scene;
    /// BORROW: ray of the caller; valid during the query; never deleted here.
    const Ray& ray;
    /// BORROW: hit record of the caller; valid during the query; never deleted here.
    RayHit* candidateHitRef;
    /// BORROW: workspace of the calling thread; valid during the query; never deleted here.
    RayQueryWorkspace* workspaceRef;
    int body;
    int meshIndex;
    int triangleIndex;

  public:
    /// BORROW: `inCandidateHitRef`: kept in attribute `candidateHitRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    _ClosestBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHitRef,
        RayQueryWorkspace* inWorkspaceRef) :
        scene(inScene), ray(inRay), candidateHitRef(inCandidateHitRef), workspaceRef(inWorkspaceRef),
        body(-1), meshIndex(-1), triangleIndex(-1)
    {
    }

    virtual BOOLEAN testRange(int first, int count, double minimumT, double& inOutBestT, BOOLEAN anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    /// BORROW: `hitTRef`: valid during the call; never deleted here.
    BOOLEAN testPrimitive(int type, int primitive, double minimumT, double maximumT, double* hitTRef)
    {
        workspaceRef->getStatistics().recordObjectIntersectionTest();
        double t;
        if ( !hitBody(type, scene, primitive, ray, candidateHitRef, workspaceRef, t) ) {
            return FALSE;
        }
        if ( !(t > minimumT) || !(t < maximumT || (t == maximumT && primitive < body)) ) {
            return FALSE;
        }
        body = primitive;
        const BOOLEAN isBody = type == PreparedSimpleScene::BODY;
        meshIndex = isBody ? candidateHitRef->getMeshIndex() : -1;
        triangleIndex = isBody ? candidateHitRef->getTriangleIndex() : -1;
        *hitTRef = t;
        return TRUE;
    }

    int getBody() const { return body; }
    int getMeshIndex() const { return meshIndex; }
    int getTriangleIndex() const { return triangleIndex; }
};

/**
Accepts the first opaque body, and accumulates the transmission coefficients
of the other ones
*/
class _OpaqueBodyTest : public PrimitiveRangeRayTest {
  private:
    /// BORROW: prepared scene of the caller; valid during the query; never deleted here.
    const PreparedSimpleScene& scene;
    /// BORROW: ray of the caller; valid during the query; never deleted here.
    const Ray& ray;
    /// BORROW: hit record of the caller; valid during the query; never deleted here.
    RayHit* candidateHitRef;
    /// BORROW: workspace of the calling thread; valid during the query; never deleted here.
    RayQueryWorkspace* workspaceRef;
    BOOLEAN recordStatistics;
    double factor;

  public:
    /// BORROW: `inCandidateHitRef`: kept in attribute `candidateHitRef` (see its owner); never
    /// deleted here.
    /// BORROW: `inWorkspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    _OpaqueBodyTest(const PreparedSimpleScene& inScene, const Ray& inRay, RayHit* inCandidateHitRef,
        RayQueryWorkspace* inWorkspaceRef, BOOLEAN inRecordStatistics) :
        scene(inScene), ray(inRay), candidateHitRef(inCandidateHitRef), workspaceRef(inWorkspaceRef),
        recordStatistics(inRecordStatistics), factor(1.0)
    {
    }

    virtual BOOLEAN testRange(int first, int count, double minimumT, double& inOutBestT, BOOLEAN anyHit, int& position)
    {
        return testRuns(scene, *this, first, count, minimumT, inOutBestT, anyHit, position);
    }

    /// BORROW: `hitTRef`: valid during the call; never deleted here.
    BOOLEAN testPrimitive(int type, int primitive, double minimumT, double maximumT, double* hitTRef)
    {
        if ( recordStatistics ) {
            workspaceRef->getStatistics().recordShadowRay();
        }
        double t;
        if ( !hitBody(type, scene, primitive, ray, candidateHitRef, workspaceRef, t) ) {
            return FALSE;
        }
        if ( t <= minimumT || t >= maximumT ) {
            return FALSE;
        }
        /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never
        /// deleted here.
        const SimpleMaterial* materialRef = scene.getBodyAppearance(primitive).getMaterial();
        const double kt = materialRef != 0 ? materialRef->getRefractionCoefficient() : 0.0;
        if ( kt <= 0.0 ) {
            factor = 0.0;
            *hitTRef = t;
            return TRUE;
        }
        factor *= kt;
        return FALSE;
    }

    double getFactor() const { return factor; }
};

/**
@return true if the body has finite bounds, copied to `boxRef`
*/
/// BORROW: `bodyRef`, `boxRef`: valid during the call; never deleted here.
static BOOLEAN finiteBounds(const SimpleBody* bodyRef, double* boxRef)
{
    GeometryBounds bounds;
    bodyRef->getWorldBounds(bounds);
    if ( bounds.getKind() != GeometryBounds::Kind::Finite ) {
        return FALSE;
    }
    boxRef[0] = bounds.getMinimum().x(); boxRef[1] = bounds.getMinimum().y(); boxRef[2] = bounds.getMinimum().z();
    boxRef[3] = bounds.getMaximum().x(); boxRef[4] = bounds.getMaximum().y(); boxRef[5] = bounds.getMaximum().z();
    return TRUE;
}

PreparedSimpleScene::PreparedSimpleScene(const ArrayList<SimpleBody*>& inBodies, SceneIndexMethod::Value indexMethod) :
    scene(), bodies(), bodyVersions(), appearances(), spheres()
{
    memset(isolationBefore, 0, sizeof(isolationBefore));
    memset(isolationAfter, 0, sizeof(isolationAfter));
    // Only the bodies that exist are primitives; a list may have null entries
    for ( long int i = 0; i < inBodies.size(); i++ ) {
        /// BORROW: element of `inBodies`; valid in this function; never deleted here.
        SimpleBody* bodyRef = inBodies.get(i);
        if ( bodyRef == 0 ) {
            continue;
        }
        double box[6];
        const BOOLEAN hasBox = indexMethod != SceneIndexMethod::BRUTE_FORCE && finiteBounds(bodyRef, box);
        double sphere[4] = {0, 0, 0, 0};
        const int type = bodyRef->queryTranslatedSphere(sphere) ? SPHERE : BODY;
        int j;
        for ( j = 0; j < 4; j++ ) {
            spheres.add(sphere[j]);
        }
        scene.addPrimitive(type, hasBox ? box : (const double*)NULL, (int)appearances.size());
        bodies.add(bodyRef);
        bodyVersions.add(bodyRef->getModificationVersion());
        for ( j = 0; j < bodyRef->getNumberOfAppearances(); j++ ) {
            appearances.add(bodyRef->getAppearance(j));
        }
    }
    scene.buildIndex(indexMethod);
}

BOOLEAN PreparedSimpleScene::hitSphere(int body, const Ray& ray, double& t) const
{
    /// BORROW: `get`; valid in this function; never deleted here.
    const double* sphereRef = &spheres.get(4L * body);
    double farT;
    return Sphere::intersectionRoots(ray.getOrigin().subtract(Vector3Dd(sphereRef[0], sphereRef[1], sphereRef[2])),
        ray.getDirection(), sphereRef[3], RayCrossingQuery(0, Double::POSITIVE_INFINITY), t, farT) != 0;
}

BOOLEAN PreparedSimpleScene::isUpToDate(const ArrayList<SimpleBody*>& currentBodies) const
{
    long int n = 0;
    for ( long int i = 0; i < currentBodies.size(); i++ ) {
        /// BORROW: element of `currentBodies`; valid in this function; never deleted here.
        const SimpleBody* bodyRef = currentBodies.get(i);
        if ( bodyRef == 0 ) {
            continue;
        }
        if ( n >= bodies.size() || bodies.get(n) != bodyRef || bodyVersions.get(n) != bodyRef->getModificationVersion() ) {
            return FALSE;
        }
        // An edited radius does not change the version of the body
        double sphere[4];
        if ( scene.getType((int)n) == SPHERE &&
             (!bodyRef->queryTranslatedSphere(sphere) || sphere[3] != spheres.get(4 * n + 3)) ) {
            return FALSE;
        }
        n++;
    }
    return n == bodies.size();
}

BOOLEAN PreparedSimpleScene::closestHit(const Ray& ray, double minimumDistance, RayHit* outHitRef, RayHit* candidateHitRef,
    RayQueryWorkspace* workspaceRef) const
{
    candidateHitRef->setStoreRay(FALSE);
    workspaceRef->getStatistics().recordSceneTraversal();
    _ClosestBodyTest test(*this, ray, candidateHitRef, workspaceRef);
    const SpatialQueryResult result = SceneRayQuery::closestHitInRanges(scene, ray, minimumDistance, 1e308, test,
        workspaceRef->getSpatialIndex());
    if ( !result.hasHit() ) {
        return FALSE;
    }
    outHitRef->resetForDistanceOnly();
    outHitRef->setHitDistance(result.getParameter());
    outHitRef->setInstanceIndex(test.getBody());
    outHitRef->setMeshIndex(test.getMeshIndex());
    outHitRef->setTriangleIndex(test.getTriangleIndex());
    return TRUE;
}

void PreparedSimpleScene::resolveSurface(const Ray& hitRay, const RayHit& firstHit, int detailMask,
    RayHit* outHitRef) const
{
    const int body = firstHit.getInstanceIndex();
    outHitRef->reset(detailMask);
    outHitRef->setRay(hitRay);
    // The primitive of the first-hit query, so the geometry need not search it again
    outHitRef->setMeshIndex(firstHit.getMeshIndex());
    outHitRef->setTriangleIndex(firstHit.getTriangleIndex());
    if ( detailMask != RayHit::DETAIL_NONE ) {
        bodies.get(body)->doExtraInformation(hitRay, hitRay.getT(), outHitRef);
        outHitRef->setRay(hitRay);
    }
    outHitRef->setInstanceIndex(body);
    // The body counts its material indices from 0
    const int bodyMaterial = outHitRef->getMaterialIndex() > 0 ? outHitRef->getMaterialIndex() : 0;
    outHitRef->setMaterialIndex(scene.getFirstMaterialIndex(body) + bodyMaterial);
}

double PreparedSimpleScene::transmittance(const Ray& ray, double minimumDistance, double maximumDistance,
    RayHit* candidateHitRef, RayQueryWorkspace* workspaceRef, BOOLEAN recordStatistics) const
{
    candidateHitRef->setStoreRay(FALSE);
    _OpaqueBodyTest test(*this, ray, candidateHitRef, workspaceRef, recordStatistics);
    SceneRayQuery::anyHitInRanges(scene, ray, minimumDistance, maximumDistance, test, workspaceRef->getSpatialIndex());
    return test.getFactor();
}
