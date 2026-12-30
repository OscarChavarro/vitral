#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayBoundary.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"

TEST(TriangleMeshTest, AccelerationStructureIsPreparedCopiedAndReleased) {
    // 1. Arrange
    TriangleMesh mesh;
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildGrid(10, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    RayHit bruteHit;

    // Action
    const BOOLEAN bruteFound = mesh.doIntersectionFirstHit(ray, &bruteHit);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == 0);

    ASSERT_TRUE(bruteFound);

    // Action
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    const TriangleAccelerationStructure *built = mesh.getAccelerationStructure();

    // Assert
    ASSERT_TRUE(built != 0);

    // Action
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == built);  // not rebuilt

    // Action
    double prepared[6];
    double* walked = mesh.getMinMax();
    const BOOLEAN boundsPrepared = mesh.getPreparedMinMax(prepared);

    // Assert
    ASSERT_TRUE(boundsPrepared);
    for (int i = 0; i < 6; i++) EXPECT_EQ(walked[i], prepared[i]);
    delete [] walked;

    // Action
    RayHit acceleratedHit;
    const BOOLEAN acceleratedFound = mesh.doIntersectionFirstHit(ray, &acceleratedHit);

    // Assert
    ASSERT_TRUE(acceleratedFound);
    EXPECT_EQ(bruteHit.getPoint(), acceleratedHit.getPoint());
    EXPECT_EQ(bruteHit.getNormal(), acceleratedHit.getNormal());

    // Action
    TriangleMesh copy(mesh);

    // Assert
    ASSERT_TRUE(copy.getAccelerationStructure() != 0);
    EXPECT_TRUE(copy.getAccelerationStructure() != built);  // deep copy

    // Action
    mesh.initTriangleArrays(0);  // a mutator releases it
    const BOOLEAN boundsStillPrepared = mesh.getPreparedMinMax(prepared);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == 0);
    EXPECT_FALSE(boundsStillPrepared);

    // Action
    copy.prepareAccelerationStructure(TriangleMeshAccelerationMethod::BRUTE_FORCE);

    // Assert
    EXPECT_TRUE(copy.getAccelerationStructure() == 0);
}

TEST(TriangleMeshTest, OrderedCrossingsCarryFaceAndFirstHitDetails) {
    // 1. Arrange
    TriangleMesh mesh;
    mesh.initVertexPositionsArray(6);
    ArrayList<double>& positions = mesh.getVertexPositions();
    const double values[] = {0,0,0, 1,0,0, 0,1,0, 0,0,2, 1,0,2, 0,1,2};
    for (int i = 0; i < 18; ++i) positions.get(i) = values[i];
    mesh.initTriangleArrays(2);
    mesh.setTriangleAt(0, Triangle(0,1,2));
    mesh.setTriangleAt(1, Triangle(3,4,5));
    mesh.initVertexUvsArray();
    ArrayList<double>& uv = mesh.getVertexUvs();
    uv.get(6)=0;
    uv.get(7)=0;
    uv.get(8)=1;
    uv.get(9)=0;
    uv.get(10)=0;
    uv.get(11)=1;
    const Ray ray = Ray::fromAffine(Vector3Dd(0.25,0.25,4), Vector3Dd(0,0,-1));
    const RayCrossingQuery query(2,4);
    RayCrossingTestCollector events;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, FALSE);
    RayBoundary boundary;
    RayHit deferred(RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, FALSE);

    // Action
    const RayCrossingSupport::Value support = mesh.emitRayCrossings(ray, query, events);
    const RayFirstHitStatus::Value firstHit = mesh.queryFirstHit(ray, query, &hit, &boundary);

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, events.roots.size());
    EXPECT_DOUBLE_EQ(2, events.roots.get(0));
    EXPECT_DOUBLE_EQ(4, events.roots.get(1));
    EXPECT_EQ(1, events.surfaceIndices.get(0));
    EXPECT_EQ(0, events.surfaceIndices.get(1));
    EXPECT_EQ(&mesh, events.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, firstHit);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(2, hit.getPoint().z());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().z());
    EXPECT_DOUBLE_EQ(0.25, hit.getU());
    EXPECT_DOUBLE_EQ(0.25, hit.getV());
    EXPECT_EQ(1, boundary.getSurfaceIndex());
    EXPECT_EQ(&mesh, boundary.getGeometry());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV,
        hit.getAvailableDetailMask());

    // Action
    RayBoundary copied(boundary);
    RayBoundary assigned;
    assigned = copied;

    // Assert
    EXPECT_EQ(1, copied.getSurfaceIndex());
    EXPECT_EQ(1, assigned.getSurfaceIndex());

    // Action
    const RayFirstHitStatus::Value detailStatus = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, detailStatus);
    EXPECT_DOUBLE_EQ(1, deferred.getNormal().z());
    EXPECT_DOUBLE_EQ(0.25, deferred.getU());
    EXPECT_DOUBLE_EQ(0.25, deferred.getV());

    // Action
    boundary.setNormalReversed(TRUE);
    const RayFirstHitStatus::Value reversedStatus = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, reversedStatus);
    EXPECT_DOUBLE_EQ(-1, deferred.getNormal().z());

    // Action
    boundary.setSurfaceIndex(99);
    const RayFirstHitStatus::Value invalidIndexStatus = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, invalidIndexStatus);
    EXPECT_FALSE(deferred.hasHitDistance());

    // Action
    const RayFirstHitStatus::Value clippedStatus = mesh.queryFirstHit(ray, RayCrossingQuery(2.1,3.9), &hit, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, clippedStatus);
    EXPECT_FALSE(hit.hasHitDistance());
    EXPECT_EQ(-1, boundary.getSurfaceIndex());
}

TEST(TriangleMeshTest, CoplanarityInvalidMeshAndEmptyAreExplicit) {
    // 1. Arrange
    TriangleMesh mesh;
    mesh.initVertexPositionsArray(6);
    ArrayList<double>& positions = mesh.getVertexPositions();
    const double values[] = {0,0,0, 1,0,0, 0,1,0, 0.25,0,0, 0.25,1,0, 0.25,0,1};
    for (int i = 0; i < 18; ++i) positions.get(i) = values[i];
    mesh.initTriangleArrays(2);
    mesh.setTriangleAt(0, Triangle(0,1,2));
    mesh.setTriangleAt(1, Triangle(3,4,5));
    const Ray ray = Ray::fromAffine(Vector3Dd(0.25,0.25,2), Vector3Dd(0,0,-1));
    RayCrossingTestCollector events;
    TriangleMesh empty;

    // Action
    const RayCrossingSupport::Value coplanarSupport = mesh.emitRayCrossings(ray, RayCrossingQuery(0,4), events);
    const RayFirstHitStatus::Value coplanarStatus = mesh.queryFirstHit(ray, RayCrossingQuery(0,4), NULL);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, coplanarSupport);
    EXPECT_TRUE(events.roots.isEmpty());
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, coplanarStatus);

    // Action
    mesh.getTriangleIndexes().get(4) = 999;
    const RayCrossingSupport::Value invalidMeshSupport = mesh.emitRayCrossings(ray, RayCrossingQuery(0,4), events);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, invalidMeshSupport);

    // Action
    GeometryBounds bounds;
    mesh.getBounds(bounds);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());

    // Action
    const RayCrossingSupport::Value emptySupport = empty.emitRayCrossings(ray, RayCrossingQuery(0,4), events);
    const RayFirstHitStatus::Value withoutDirection = empty.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd()), RayCrossingQuery(0,4), NULL);
    const RayFirstHitStatus::Value withTolerance = empty.queryFirstHit(ray, RayCrossingQuery(0,4,0.01), NULL);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Supported, emptySupport);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, withoutDirection);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, withTolerance);
}

TEST(TriangleMeshTest, MathematicalCopyDoesNotBorrowOwnedAppearance) {
    // 1. Arrange
    TriangleMesh* copied = NULL;
    {
        TriangleMesh original;
        original.initVertexPositionsArray(3);
        ArrayList<double>& positions = original.getVertexPositions();
        const double values[] = {0,0,0, 1,0,0, 0,1,0};
        for (int i = 0; i < 9; ++i) positions.get(i) = values[i];
        original.initTriangleArrays(1);
        original.setTriangleAt(0, Triangle(0,1,2));
        ArrayList<SimpleMaterial*> materials;
        materials.add(new SimpleMaterial());
        original.setMaterials(materials);
        original.setOwnsMaterials(TRUE);

        // Action
        copied = vitralTestCast(original.copyGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);

        // Assert
        ASSERT_NE(NULL, copied);
        EXPECT_TRUE(copied->getMaterials().isEmpty());
    }

    // Action
    RayBoundary boundary;
    const RayFirstHitStatus::Value status = copied->queryFirstHit(
        Ray::fromAffine(Vector3Dd(0.25,0.25,1), Vector3Dd(0,0,-1)),
        RayCrossingQuery(0,2), NULL, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_EQ(copied, boundary.getGeometry());
    delete copied;
}

VITRAL_TEST_MAIN()
