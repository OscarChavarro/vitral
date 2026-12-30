#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

namespace {

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
class TriangleAccelerationTestRandom {
  private:
    unsigned long state;
  public:
    explicit TriangleAccelerationTestRandom(unsigned long seed) : state(seed) {}
    double next()
    {
        state = (state * 1103515245UL + 12345UL) & 0x7fffffffUL;
        return (double)state / 2147483648.0;
    }
};

}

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

// Triangle soup: overlapping triangles of mixed sizes in [-1, 1]^3.
static void buildSoup(int triangleCount, java::ArrayList<double> &positions,
    java::ArrayList<int> &indexes)
{
    TriangleAccelerationTestRandom random(7);
    for (int i = 0; i < triangleCount; i++) {
        const double cx = random.next() * 2 - 1;
        const double cy = random.next() * 2 - 1;
        const double cz = random.next() * 2 - 1;
        const double size = random.next() < 0.1 ? 0.8 : 0.08;
        for (int k = 0; k < 3; k++) {
            addVertex(positions, cx + (random.next() - 0.5) * size,
                cy + (random.next() - 0.5) * size, cz + (random.next() - 0.5) * size);
        }
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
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

static Ray randomRay(TriangleAccelerationTestRandom &random, int k)
{
    const Vector3Dd origin(random.next() * 6 - 3, random.next() * 6 - 3, random.next() * 6 - 3);
    Vector3Dd target(random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1);
    Vector3Dd direction = target.subtract(origin).normalized();
    // Some rays exactly parallel to the axes, through vertices and edges.
    if (k % 7 == 0) direction = Vector3Dd(0, 0, k % 2 == 0 ? -1 : 1);
    if (k % 11 == 0) return Ray(Vector3Dd(0, 0, 2), Vector3Dd(0, 0, -1));
    if (k % 13 == 0) return Ray(Vector3Dd(-0.5, 0.25, 2), Vector3Dd(0, 0, -1));
    return Ray(origin, direction);
}

// Many small meshes, as an OBJ file split in groups: the top level hierarchy
// must give the hit of the linear loop over the meshes (mesh, triangle,
// point, normal), including meshes sharing an edge.
TEST(TriangleMeshGroupTest, MeshHierarchyHitsMatchLinearLoop) {
    // 1. Arrange
    TriangleMeshGroup linear;
    TriangleMeshGroup accelerated;
    for (int m = 0; m < 60; m++) {
        java::ArrayList<double> positions;
        java::ArrayList<int> indexes;
        if (m % 3 == 0) {
            buildGrid(4, positions, indexes);
            for (long int i = 0; i < positions.size(); i += 3) {
                positions.get(i) = positions.get(i) * 0.2 + (m % 6) * 0.3 - 0.9;
                positions.get(i + 1) = positions.get(i + 1) * 0.2 + (m / 6) * 0.2 - 0.9;
            }
        }
        else {
            buildSoup(40, positions, indexes);
        }
        TriangleMesh mesh;
        mesh.getVertexPositions() = positions;
        mesh.getTriangleIndexes() = indexes;
        linear.addMesh(mesh);
        accelerated.addMesh(mesh);
    }
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    ASSERT_TRUE(accelerated.getMeshHierarchy() != 0);
    ASSERT_TRUE(linear.getMeshHierarchy() == 0);
    double preparedBounds[6];
    ASSERT_TRUE(accelerated.getPreparedMinMax(preparedBounds));
    TriangleAccelerationTestRandom random(5);
    int hits = 0;

    // Action
    double* walked = accelerated.getMinMax();

    // Assert
    for (int i = 0; i < 6; i++) EXPECT_EQ(walked[i], preparedBounds[i]) << i;
    delete [] walked;

    // Action / Assert
    for (int k = 0; k < 3000; k++) {
        const Ray ray = randomRay(random, k);
        RayHit hit0;
        RayHit hit1;
        const bool found0 = linear.doIntersectionFirstHit(ray, &hit0);
        const bool found1 = accelerated.doIntersectionFirstHit(ray, &hit1);
        ASSERT_EQ(found0, found1) << "ray " << k;
        // The identity of the hit travels in the hit, not in the group
        EXPECT_EQ(hit0.getMeshIndex(), hit1.getMeshIndex()) << "ray " << k;
        EXPECT_EQ(hit0.getTriangleIndex(), hit1.getTriangleIndex()) << "ray " << k;
        EXPECT_EQ(found0, hit0.getMeshIndex() >= 0) << "ray " << k;
        EXPECT_EQ(found0, hit0.getTriangleIndex() >= 0) << "ray " << k;
        if (found0) {
            hits++;
            EXPECT_EQ(hit0.getPoint(), hit1.getPoint()) << "ray " << k;
            EXPECT_EQ(hit0.getNormal(), hit1.getNormal()) << "ray " << k;
        }
    }

    // Assert
    EXPECT_GT(hits, 300);

    // Action
    accelerated.addMesh(TriangleMesh()); // drops the top level

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);

    // Action
    accelerated.prepareAccelerationStructures(TriangleMeshAccelerationMethod::BRUTE_FORCE);

    // Assert
    EXPECT_TRUE(accelerated.getMeshHierarchy() == 0);
}

TEST(TriangleMeshGroupTest, given_negativeCoordinates_when_askingTheBox_then_itContainsOnlyTheMeshes) {
    // 1. Arrange
    static const double EXPECTED[6] = {-14, -15, -16, -1, -2, -3};
    TriangleMeshGroup group;
    for ( int i = 0; i < 2; i++ ) {
        TriangleMesh mesh;
        mesh.initVertexPositionsArray(2);
        for ( int k = 0; k < 6; k++ ) {
            mesh.getVertexPositions().set(k, -10.0*i - 1 - k);
        }
        group.addMesh(mesh);
    }

    // Action
    double *minMax = group.getMinMax();

    // Assert
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], minMax[i]) << i;
    }
    delete[] minMax;
}

// Two unit triangles on the planes z = 0 and z = 1
static void addTwoTriangles(java::ArrayList<TriangleMesh> &meshes) {
    for ( int i = 0; i < 2; i++ ) {
        static const double POSITIONS[9] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
        TriangleMesh mesh;
        mesh.initVertexPositionsArray(3);
        mesh.initTriangleArrays(1);
        for ( int k = 0; k < 9; k++ ) {
            mesh.getVertexPositions().set(k, POSITIONS[k] + (k % 3 == 2 ? i : 0));
        }
        for ( int k = 0; k < 3; k++ ) {
            mesh.getTriangleIndexes().set(k, k);
        }
        mesh.calculateNormals();
        meshes.add(mesh);
    }
}

TEST(TriangleMeshGroupTest, given_aPreparedGroup_when_copied_then_theCopyIsPreparedToo) {
    // 1. Arrange
    java::ArrayList<TriangleMesh> meshes;
    addTwoTriangles(meshes);
    TriangleMeshGroup group(meshes);
    group.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
    const Ray ray(Vector3Dd(0.2, 0.2, 5), Vector3Dd(0, 0, -1));
    double bounds[6];

    // Action
    TriangleMeshGroup copy(group);
    group.setMeshes(java::ArrayList<TriangleMesh>());

    // Assert
    static const double EXPECTED[6] = {0, 0, 0, 1, 1, 1};
    EXPECT_EQ(0, group.getMeshes().size());
    EXPECT_FALSE(group.getPreparedMinMax(bounds));
    ASSERT_EQ(2, copy.getMeshes().size());
    EXPECT_EQ(group.getArrayAllocator(), copy.getArrayAllocator());
    ASSERT_TRUE(copy.getMeshHierarchy() != nullptr);
    ASSERT_TRUE(copy.getPreparedMinMax(bounds));
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(EXPECTED[i], bounds[i]) << i;
    }
    RayHit hit;
    ASSERT_TRUE(copy.doIntersectionFirstHit(ray, &hit));
    EXPECT_EQ(1, hit.getMeshIndex());
    EXPECT_NEAR(4, hit.getHitDistance(), 1e-12);
}

TEST(TriangleMeshGroupTest, given_aGroup_when_measured_then_itHasTheSizeOfItsMeshes) {
    // 1. Arrange
    java::ArrayList<TriangleMesh> meshes;
    addTwoTriangles(meshes);
    TriangleMeshGroup empty;
    TriangleMeshGroup group;
    group.setMeshes(meshes);
    const int meshSize = meshes.get(0).getSizeInBytes();

    // Action
    const int size = group.getSizeInBytes() - empty.getSizeInBytes();

    // Assert
    // And a pointer to each one, of up to 8 bytes
    EXPECT_GT(size, 2*meshSize);
    EXPECT_LE(size, 2*(meshSize + 8));
    EXPECT_STREQ("TriangleMeshGroup < #Mesh: 2 >", group.toString().c_str());
    TriangleMeshGroup* exported = group.exportToTriangleMeshGroup();
    EXPECT_NE(&group, exported);
    EXPECT_EQ(group.getMeshes().size(), exported->getMeshes().size());
    EXPECT_STREQ(group.toString().c_str(), exported->toString().c_str());
    delete exported;
}

TEST(TriangleMeshGroupTest, given_aPoint_when_testingContainment_then_itIsInTheLimitOfAnyMesh) {
    // 1. Arrange
    java::ArrayList<TriangleMesh> meshes;
    addTwoTriangles(meshes);
    TriangleMeshGroup group(meshes);

    // Action / Assert
    EXPECT_EQ(static_cast<int>(Geometry::LIMIT), group.doContainmentTest(Vector3Dd(0.2, 0.2, 0), 0.01));
    EXPECT_EQ(static_cast<int>(Geometry::LIMIT), group.doContainmentTest(Vector3Dd(0.2, 0.2, 1), 0.01));
    EXPECT_EQ(static_cast<int>(Geometry::OUTSIDE), group.doContainmentTest(Vector3Dd(0.2, 0.2, 0.5), 0.01));
}

TEST(TriangleMeshGroupTest, given_aHit_when_itsDetailIsAsked_then_itIsTheOneOfItsMesh) {
    // 1. Arrange
    java::ArrayList<TriangleMesh> meshes;
    addTwoTriangles(meshes);
    TriangleMeshGroup group(meshes);
    const Ray ray(Vector3Dd(0.2, 0.3, 5), Vector3Dd(0, 0, -1));
    RayHit hit;
    RayHit withoutMesh;
    ASSERT_TRUE(group.doIntersectionFirstHit(ray, &hit));

    // Action
    group.doExtraInformation(ray, 4, &hit);
    group.doExtraInformation(ray, 4, &withoutMesh);

    // Assert
    EXPECT_EQ(1, hit.getMeshIndex());
    EXPECT_LT(hit.getPoint().subtract(Vector3Dd(0.2, 0.3, 1)).length(), 1e-12);
    EXPECT_LT(hit.getNormal().subtract(Vector3Dd(0, 0, 1)).length(), 1e-12);
    EXPECT_EQ(1, withoutMesh.getMeshIndex());
    EXPECT_LT(withoutMesh.getPoint().subtract(hit.getPoint()).length(), 1e-12);
}

TEST(TriangleMeshGroupTest, given_sharedResources_when_theGroupOwnsThem_then_eachOneIsDeletedOnce) {
    // 1. Arrange
    static int numberOfDeletions;
    class CountedMaterial : public SimpleMaterial {
      public:
        ~CountedMaterial() override { numberOfDeletions++; }
    };
    class CountedImage : public RGBImageUncompressed {
      public:
        ~CountedImage() override { numberOfDeletions++; }
    };
    numberOfDeletions = 0;
    java::ArrayList<SimpleMaterial*> materials;
    java::ArrayList<Image*> textures;
    materials.add(new CountedMaterial());
    materials.add(nullptr);
    textures.add(new CountedImage());
    textures.add(nullptr);
    TriangleMeshGroup *group = new TriangleMeshGroup();
    for ( int i = 0; i < 2; i++ ) {
        TriangleMesh mesh;
        mesh.setMaterials(materials);
        mesh.setTextures(textures);
        group->addMesh(mesh);
    }

    // Action
    group->takeOwnershipOfMeshResources();
    group->takeOwnershipOfMeshResources();
    const int before = numberOfDeletions;
    delete group;

    // Assert
    EXPECT_EQ(0, before);
    EXPECT_EQ(2, numberOfDeletions);
}
