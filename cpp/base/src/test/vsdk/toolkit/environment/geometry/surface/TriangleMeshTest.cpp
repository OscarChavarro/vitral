#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/element/Triangle.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

static void addVertex(java::ArrayList<double> &positions, double x, double y, double z)
{
    positions.add(x);
    positions.add(y);
    positions.add(z);
}

static void addTriangle(java::ArrayList<int> &indexes, int a, int b, int c)
{
    indexes.add(a);
    indexes.add(b);
    indexes.add(c);
}

// Closed height field with shared vertices and edges, and an axis aligned
// flat part (zero thickness boxes) to exercise ties and degenerate slabs.
static void buildGrid(int n, java::ArrayList<double> &positions, java::ArrayList<int> &indexes)
{
    for (int j = 0; j <= n; j++) {
        for (int i = 0; i <= n; i++) {
            const double x = (double)i / n * 2 - 1;
            const double y = (double)j / n * 2 - 1;
            const double z = x < 0 ? 0.0 : 0.3 * x * y;
            addVertex(positions, x, y, z);
        }
    }
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            const int a = j * (n + 1) + i;
            addTriangle(indexes, a, a + 1, a + n + 2);
            addTriangle(indexes, a, a + n + 2, a + n + 1);
        }
    }
}

TEST(TriangleMeshTest, AccelerationStructureIsPreparedCopiedAndReleased) {
    // 1. Arrange
    TriangleMesh mesh;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(10, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    RayHit bruteHit;
    double prepared[6];
    RayHit acceleratedHit;

    // Action
    const bool intersects1 = mesh.doIntersectionFirstHit(ray, &bruteHit);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == 0);
    ASSERT_TRUE(intersects1);

    // Action
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    const TriangleAccelerationStructure *built = mesh.getAccelerationStructure();

    // Assert
    ASSERT_TRUE(built != 0);

    // Action
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == built); // not rebuilt
    ASSERT_TRUE(mesh.getPreparedMinMax(prepared));
    double* walked = mesh.getMinMax();
    for (int i = 0; i < 6; i++) EXPECT_EQ(walked[i], prepared[i]) << i;
    delete [] walked;

    // Action
    TriangleMesh copy(mesh);
    const bool intersects2 = mesh.doIntersectionFirstHit(ray, &acceleratedHit);

    // Assert
    ASSERT_TRUE(intersects2);
    EXPECT_EQ(bruteHit.getPoint(), acceleratedHit.getPoint());
    EXPECT_EQ(bruteHit.getNormal(), acceleratedHit.getNormal());
    ASSERT_TRUE(copy.getAccelerationStructure() != 0);
    EXPECT_TRUE(copy.getAccelerationStructure() != built); // deep copy

    // Action
    mesh.initTriangleArrays(0); // a mutator releases it
    copy.prepareAccelerationStructure(TriangleMeshAccelerationMethod::BRUTE_FORCE);

    // Assert
    EXPECT_TRUE(mesh.getAccelerationStructure() == 0);
    EXPECT_FALSE(mesh.getPreparedMinMax(prepared));
    EXPECT_TRUE(copy.getAccelerationStructure() == 0);
}

TEST(TriangleMeshTest, OrderedCrossingsCarryFaceAndFirstHitDetails) {
    // 1. Arrange
    TriangleMesh mesh;
    mesh.initVertexPositionsArray(6);
    java::ArrayList<double>& positions = mesh.getVertexPositions();
    const double values[] = {0,0,0, 1,0,0, 0,1,0, 0,0,2, 1,0,2, 0,1,2};
    for (int i = 0; i < 18; ++i) positions.get(i) = values[i];
    mesh.initTriangleArrays(2);
    mesh.setTriangleAt(0, Triangle(0,1,2));
    mesh.setTriangleAt(1, Triangle(3,4,5));
    mesh.initVertexUvsArray();
    java::ArrayList<double>& uv = mesh.getVertexUvs();
    uv.get(6)=0; uv.get(7)=0; uv.get(8)=1; uv.get(9)=0; uv.get(10)=0; uv.get(11)=1;
    const Ray ray = Ray::fromAffine(Vector3Dd(0.25,0.25,4), Vector3Dd(0,0,-1));
    const RayCrossingQuery query(2,4);
    RayCrossingTestCollector events;
    RayHit hit(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);
    RayBoundary boundary;
    RayBoundary assigned;
    RayHit deferred(RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV, false);

    // Action
    const RayCrossingSupport support = mesh.emitRayCrossings(ray, query, events);
    const RayFirstHitStatus status1 = mesh.queryFirstHit(ray, query, &hit, &boundary);
    RayBoundary copied(boundary);
    assigned = copied;

    // Assert
    ASSERT_EQ(RayCrossingSupport::Supported, support);
    ASSERT_EQ(2, events.roots.size());
    EXPECT_DOUBLE_EQ(2, events.roots.get(0));
    EXPECT_DOUBLE_EQ(4, events.roots.get(1));
    EXPECT_EQ(1, events.surfaceIndices.get(0));
    EXPECT_EQ(0, events.surfaceIndices.get(1));
    EXPECT_EQ(&mesh, events.geometries.get(0));
    ASSERT_EQ(RayFirstHitStatus::Hit, status1);
    EXPECT_DOUBLE_EQ(2, hit.getHitDistance());
    EXPECT_DOUBLE_EQ(2, hit.getPoint().z());
    EXPECT_DOUBLE_EQ(1, hit.getNormal().z());
    EXPECT_DOUBLE_EQ(0.25, hit.getU());
    EXPECT_DOUBLE_EQ(0.25, hit.getV());
    EXPECT_EQ(1, boundary.getSurfaceIndex());
    EXPECT_EQ(&mesh, boundary.getGeometry());
    EXPECT_EQ(RayHit::DETAIL_POINT | RayHit::DETAIL_NORMAL | RayHit::DETAIL_UV,
        hit.getAvailableDetailMask());
    EXPECT_EQ(1, copied.getSurfaceIndex());
    EXPECT_EQ(1, assigned.getSurfaceIndex());

    // Action
    const RayFirstHitStatus status2 = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status2);
    EXPECT_DOUBLE_EQ(1, deferred.getNormal().z());
    EXPECT_DOUBLE_EQ(0.25, deferred.getU());
    EXPECT_DOUBLE_EQ(0.25, deferred.getV());

    // Action
    boundary.setNormalReversed(true);
    const RayFirstHitStatus status3 = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    ASSERT_EQ(RayFirstHitStatus::Hit, status3);
    EXPECT_DOUBLE_EQ(-1, deferred.getNormal().z());

    // Action
    boundary.setSurfaceIndex(99);
    const RayFirstHitStatus status4 = mesh.querySurfaceDetail(ray, boundary, &deferred);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status4);
    EXPECT_FALSE(deferred.hasHitDistance());

    // Action
    const RayFirstHitStatus status5 =
        mesh.queryFirstHit(ray, RayCrossingQuery(2.1,3.9), &hit, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Miss, status5);
    EXPECT_FALSE(hit.hasHitDistance());
    EXPECT_EQ(-1, boundary.getSurfaceIndex());
}

TEST(TriangleMeshTest, CoplanarityInvalidMeshAndEmptyAreExplicit) {
    // 1. Arrange
    TriangleMesh mesh;
    mesh.initVertexPositionsArray(6);
    java::ArrayList<double>& positions = mesh.getVertexPositions();
    const double values[] = {0,0,0, 1,0,0, 0,1,0, 0.25,0,0, 0.25,1,0, 0.25,0,1};
    for (int i = 0; i < 18; ++i) positions.get(i) = values[i];
    mesh.initTriangleArrays(2);
    mesh.setTriangleAt(0, Triangle(0,1,2));
    mesh.setTriangleAt(1, Triangle(3,4,5));
    const Ray ray = Ray::fromAffine(Vector3Dd(0.25,0.25,2), Vector3Dd(0,0,-1));
    RayCrossingTestCollector events;
    GeometryBounds bounds;
    TriangleMesh empty;

    // Action
    const RayCrossingSupport support1 = mesh.emitRayCrossings(ray, RayCrossingQuery(0,4), events);
    const RayFirstHitStatus status1 = mesh.queryFirstHit(ray, RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status2 = empty.queryFirstHit(
        Ray::fromAffine(Vector3Dd(), Vector3Dd()), RayCrossingQuery(0,4), nullptr);
    const RayFirstHitStatus status3 = empty.queryFirstHit(ray, RayCrossingQuery(0,4,0.01), nullptr);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, support1);
    EXPECT_TRUE(events.roots.isEmpty());
    EXPECT_EQ(RayFirstHitStatus::Indeterminate, status1);

    // Action
    mesh.getTriangleIndexes().get(4) = 999;
    mesh.getBounds(bounds);
    const RayCrossingSupport support2 = mesh.emitRayCrossings(ray, RayCrossingQuery(0,4), events);
    const RayCrossingSupport support3 = empty.emitRayCrossings(ray, RayCrossingQuery(0,4), events);

    // Assert
    EXPECT_EQ(RayCrossingSupport::Indeterminate, support2);
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, bounds.getKind());
    EXPECT_EQ(RayCrossingSupport::Supported, support3);
    EXPECT_EQ(RayFirstHitStatus::InvalidInput, status2);
    EXPECT_EQ(RayFirstHitStatus::Unsupported, status3);
}

TEST(TriangleMeshTest, MathematicalCopyDoesNotBorrowOwnedAppearance) {
    // 1. Arrange
    TriangleMesh* copied = nullptr;
    RayBoundary boundary;

    // Action / Assert
    {
        TriangleMesh original;
        original.initVertexPositionsArray(3);
        java::ArrayList<double>& positions = original.getVertexPositions();
        const double values[] = {0,0,0, 1,0,0, 0,1,0};
        for (int i = 0; i < 9; ++i) positions.get(i) = values[i];
        original.initTriangleArrays(1);
        original.setTriangleAt(0, Triangle(0,1,2));
        java::ArrayList<SimpleMaterial*> materials;
        materials.add(new SimpleMaterial());
        original.setMaterials(materials);
        original.setOwnsMaterials(true);
        copied = dynamic_cast<TriangleMesh*>(original.copyGeometry());
        ASSERT_NE(nullptr, copied);
        EXPECT_TRUE(copied->getMaterials().isEmpty());
    }

    // Action
    const RayFirstHitStatus status = copied->queryFirstHit(
        Ray::fromAffine(Vector3Dd(0.25,0.25,1), Vector3Dd(0,0,-1)),
        RayCrossingQuery(0,2), nullptr, &boundary);

    // Assert
    EXPECT_EQ(RayFirstHitStatus::Hit, status);
    EXPECT_EQ(copied, boundary.getGeometry());
    delete copied;
}

namespace {

class CountingAllocator : public ArrayAllocator {
  public:
    long int doubles;
    long int integers;

    CountingAllocator() : doubles(0), integers(0) {}
    void allocateFloat64(java::ArrayList<double> &outArray, long int length) override
    {
        doubles += length;
        HeapArrayAllocator::getInstance()->allocateFloat64(outArray, length);
    }
    void allocateFloat32(java::ArrayList<float> &outArray, long int length) override
    {
        HeapArrayAllocator::getInstance()->allocateFloat32(outArray, length);
    }
    void allocateInt32(java::ArrayList<int> &outArray, long int length) override
    {
        integers += length;
        HeapArrayAllocator::getInstance()->allocateInt32(outArray, length);
    }
    void allocateUint8(java::ArrayList<char> &outArray, long int length) override
    {
        HeapArrayAllocator::getInstance()->allocateUint8(outArray, length);
    }
    void allocateUint32(java::ArrayList<unsigned int> &outArray, long int length) override
    {
        HeapArrayAllocator::getInstance()->allocateUint32(outArray, length);
    }
    void allocateUint8Buffer(java::ArrayList<char> &outArray, long int length) override
    {
        HeapArrayAllocator::getInstance()->allocateUint8Buffer(outArray, length);
    }
};

}

TEST(TriangleMeshTest, given_aMesh_when_itsAllocatorChanges_then_itsArraysMoveWithTheirValues) {
    // 1. Arrange
    TriangleMesh mesh;
    CountingAllocator allocator;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(4, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    mesh.initVertexUvsArray();

    // Action
    mesh.setArrayAllocator(&allocator);

    // Assert
    EXPECT_EQ(&allocator, mesh.getArrayAllocator());
    EXPECT_EQ(positions.size() + 2*mesh.getNumVertices(), allocator.doubles);
    EXPECT_EQ(indexes.size(), allocator.integers);
    ASSERT_EQ(positions.size(), mesh.getVertexPositions().size());
    ASSERT_EQ(indexes.size(), mesh.getTriangleIndexes().size());
    for ( long int i = 0; i < positions.size(); i++ ) {
        ASSERT_EQ(positions.get(i), mesh.getVertexPositions().get(i));
    }
    for ( long int i = 0; i < indexes.size(); i++ ) {
        ASSERT_EQ(indexes.get(i), mesh.getTriangleIndexes().get(i));
    }

    // Action
    mesh.initVertexNormalsArray();

    // Assert
    EXPECT_EQ(positions.size()*2 + 2*mesh.getNumVertices(), allocator.doubles);
}

TEST(TriangleMeshTest, given_aMesh_when_prepared_then_itsSizeGrowsUntilTheStructureIsReleased) {
    // 1. Arrange
    TriangleMesh mesh;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    const int emptySize = mesh.getSizeInBytes();
    buildGrid(4, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    const bool isPreparedAtFirst = mesh.isPrepared();
    const int arraysSize = mesh.getSizeInBytes();

    // Action
    mesh.calculateNormals();
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    const int preparedSize = mesh.getSizeInBytes();
    const bool isPrepared = mesh.isPrepared();
    mesh.releaseAccelerationStructure();

    // Assert
    EXPECT_FALSE(isPreparedAtFirst);
    EXPECT_TRUE(isPrepared);
    EXPECT_TRUE(mesh.isPrepared());
    // Doubles of 8 bytes and integers of 4
    EXPECT_EQ(emptySize + 8*positions.size() + 4*indexes.size(), arraysSize);
    const long int normals = mesh.getVertexNormals().size() + mesh.getTriangleNormals().size();
    EXPECT_EQ(arraysSize + 8*normals, mesh.getSizeInBytes());
    EXPECT_GT(preparedSize, mesh.getSizeInBytes());
}

TEST(TriangleMeshTest, given_texturesAndRanges_when_readByIndex_then_onlyTheValidOnesAreGiven) {
    // 1. Arrange
    TriangleMesh mesh;
    RGBImageUncompressed first;
    RGBImageUncompressed second;
    java::ArrayList<Image*> textures;
    java::ArrayList< java::ArrayList<int> > ranges;
    java::ArrayList<int> range;
    textures.add(&first);
    textures.add(nullptr);
    range.add(7);
    range.add(1);
    ranges.add(range);
    mesh.setTextures(textures);
    mesh.setTextureRanges(ranges);
    mesh.setMaterialRanges(ranges);
    mesh.initVertexPositionsArray(3);

    // Action
    mesh.setTextureAt(1, &second);

    // Assert
    EXPECT_EQ(&first, mesh.getTextureAt(0));
    EXPECT_EQ(&second, mesh.getTextureAt(1));
    EXPECT_EQ(2, mesh.getTextures().size());
    EXPECT_EQ(7, mesh.getTextureRangeAt(0).get(0));
    EXPECT_EQ(1, mesh.getTextureRangeAt(0).get(1));
    EXPECT_EQ(7, mesh.getMaterialRangeAt(0).get(0));
    EXPECT_EQ(1, mesh.getTextureRanges().size());
    // Nothing is selected at first
    ASSERT_EQ(3, mesh.getVertexSelections().size());
    for ( int i = 0; i < 3; i++ ) {
        EXPECT_FALSE(mesh.getVertexSelections().get(i));
    }
}

TEST(TriangleMeshTest, given_wrongArrays_when_askingTheBounds_then_theyAreIndeterminate) {
    // 1. Arrange
    TriangleMesh mesh;
    GeometryBounds whole;
    GeometryBounds notFinite;
    GeometryBounds wrongIndex;
    GeometryBounds withoutTriangles;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(2, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;

    // Action
    mesh.getBounds(whole);
    mesh.getVertexPositions().set(3*indexes.get(0), java::Double::POSITIVE_INFINITY);
    mesh.getBounds(notFinite);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes().set(1, mesh.getNumVertices());
    mesh.getBounds(wrongIndex);
    mesh.initTriangleArrays(0);
    mesh.getBounds(withoutTriangles);

    // Assert
    EXPECT_EQ(GeometryBounds::Kind::Finite, whole.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, notFinite.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Indeterminate, wrongIndex.getKind());
    EXPECT_EQ(GeometryBounds::Kind::Empty, withoutTriangles.getKind());
}

TEST(TriangleMeshTest, given_aRay_when_onlyTheRayIsAsked_then_itEndsAtTheHit) {
    // 1. Arrange
    TriangleMesh mesh;
    java::ArrayList<double> positions;
    java::ArrayList<int> indexes;
    buildGrid(10, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    const Ray ray(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    RayHit hit;
    ASSERT_TRUE(mesh.doIntersectionFirstHit(ray, &hit));

    // Action
    Ray *found = mesh.doIntersectionFirstHit(ray);
    Ray *missed = mesh.doIntersectionFirstHit(Ray(Vector3Dd(50, 0, 2), Vector3Dd(0, 0, -1)));

    // Assert
    ASSERT_NE(nullptr, found);
    EXPECT_EQ(hit.getHitDistance(), found->getT());
    EXPECT_EQ(nullptr, missed);
    delete found;
}
