#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"

static Matrix4x4d instanceTransform(int k)
{
    const Matrix4x4d identity;
    const Matrix4x4d rotation = identity.axisRotation(0.3 + 0.7 * k, 1.0, 0.5 * k, 0.25);
    const Matrix4x4d scale = identity.scale(0.2 + 0.05 * (k % 3), 0.25, 0.15 + 0.05 * (k % 2));
    const Matrix4x4d translation = identity.translation(
        (k % 5) * 0.6 - 1.2, ((k / 5) % 5) * 0.6 - 1.2, (k % 3) * 0.4 - 0.4);
    return translation.multiply(rotation.multiply(scale));
}

// Closest hit over transformed copies of meshes: the visitor of the
// instance hierarchy tests one mesh hierarchy in object space.
class _InstanceTestClosestHit : public BinnedSahInstanceVisitor {
  public:
    const ArrayList<BinnedSahTriangleHierarchy *> &meshes;
    const ArrayList<int> &meshOfInstance;
    const ArrayList<ArrayList<double> > &positions;
    const ArrayList<ArrayList<int> > &indexes;
    int bestInstance;
    int bestTriangle;
    _InstanceTestClosestHit(const ArrayList<BinnedSahTriangleHierarchy *> &inMeshes,
        const ArrayList<int> &inMeshOfInstance,
        const ArrayList<ArrayList<double> > &inPositions,
        const ArrayList<ArrayList<int> > &inIndexes)
        : meshes(inMeshes), meshOfInstance(inMeshOfInstance), positions(inPositions),
          indexes(inIndexes), bestInstance(-1), bestTriangle(-1) {}
    void visit(int instance, const Ray &objectRay, double &inOutBestT)
    {
        const int m = meshOfInstance.get(instance);
        double t, u, v;
        int triangle;
        if (!meshes.get(m)->firstHit(objectRay, positions.get(m), indexes.get(m), t, u, v, triangle)) return;
        if (t < inOutBestT || (t == inOutBestT && instance < bestInstance)) {
            inOutBestT = t;
            bestInstance = instance;
            bestTriangle = triangle;
        }
    }
};

TEST(BinnedSahInstanceHierarchyTest, TransformedInstancesMatchLinearLoop) {
    // 1. Arrange
    ArrayList<ArrayList<double> > positions;
    ArrayList<ArrayList<int> > indexes;
    ArrayList<BinnedSahTriangleHierarchy *> meshes;
    int m;
    int k;
    int c;
    for (m = 0; m < 3; m++) {
        ArrayList<double> p;
        ArrayList<int> i;
        if (m == 1) buildGrid(6, p, i); else buildSoup(60 + 40 * m, p, i);
        positions.add(p);
        indexes.add(i);
    }
    // Built after the arrays stop moving (the hierarchies keep no pointers,
    // the arrays are passed again on each query).
    for (m = 0; m < 3; m++) {
        BinnedSahTriangleHierarchy *h = new BinnedSahTriangleHierarchy();
        h->build(positions.get(m), indexes.get(m));
        meshes.add(h);
    }
    ArrayList<double> objectBoxes;
    ArrayList<Matrix4x4d> transforms;
    ArrayList<int> meshOfInstance;
    for (k = 0; k < 40; k++) {
        const int mesh = k % 3;
        double bounds[6];
        meshes.get(mesh)->getVertexBounds(bounds);
        for (c = 0; c < 6; c++) objectBoxes.add(bounds[c]);
        transforms.add(instanceTransform(k));
        meshOfInstance.add(mesh);
    }
    // One empty instance: never reached.
    for (c = 0; c < 3; c++) objectBoxes.add(1.0);
    for (c = 0; c < 3; c++) objectBoxes.add(-1.0);
    transforms.add(Matrix4x4d());
    meshOfInstance.add(0);

    BinnedSahInstanceHierarchy instances;

    // Action
    instances.build(objectBoxes, transforms);

    // Assert
    ASSERT_EQ(41, instances.getInstanceCount());
    EXPECT_LE(instances.getHierarchy().getDepth(), BinnedSahHierarchy::MAXIMUM_DEPTH);

    // Action / Assert
    TriangleAccelerationTestRandom random(23);
    int hits = 0;
    for (k = 0; k < 2000; k++) {
        const Ray ray = randomRay(random, k);
        _InstanceTestClosestHit linear(meshes, meshOfInstance, positions, indexes);
        double linearT = 1e308;
        for (int i = 0; i < 40; i++) {
            linear.visit(i, instances.toObjectSpace(i, ray), linearT);
        }
        _InstanceTestClosestHit accelerated(meshes, meshOfInstance, positions, indexes);
        double acceleratedT = 1e308;
        instances.traverseClosest(ray, accelerated, acceleratedT);
        ASSERT_EQ(linear.bestInstance, accelerated.bestInstance);
        EXPECT_EQ(linear.bestTriangle, accelerated.bestTriangle);
        EXPECT_EQ(linearT, acceleratedT);
        if (linear.bestInstance >= 0) hits++;
    }

    // Assert
    EXPECT_GT(hits, 200);
    for (m = 0; m < meshes.size(); m++) delete meshes.get(m);
}

TEST(BinnedSahInstanceHierarchyTest, ObjectRayKeepsWorldParameter) {
    // 1. Arrange
    ArrayList<double> objectBoxes;
    int c;
    for (c = 0; c < 3; c++) objectBoxes.add(-1.0);
    for (c = 0; c < 3; c++) objectBoxes.add(1.0);
    ArrayList<Matrix4x4d> transforms;
    transforms.add(instanceTransform(7));
    BinnedSahInstanceHierarchy instances;
    instances.build(objectBoxes, transforms);
    const Ray world(Vector3Dd(0.3, -2, 0.7), Vector3Dd(0.1, 1, -0.2));

    // Action
    const Ray object = instances.toObjectSpace(0, world);
    // The point at t in object space, taken back, is the world point at t.
    const double t = 1.7;
    const Vector3Dd objectPoint = object.getOrigin().add(object.getDirection().multiply(t));
    const Vector3Dd back = BinnedSahInstanceHierarchy::transformPoint(
        instances.getObjectToWorld(0), objectPoint);
    const Vector3Dd expected = world.getOrigin().add(world.getDirection().multiply(t));

    // Assert
    EXPECT_NEAR(expected.x(), back.x(), 1e-12);
    EXPECT_NEAR(expected.y(), back.y(), 1e-12);
    EXPECT_NEAR(expected.z(), back.z(), 1e-12);
}

VITRAL_TEST_MAIN()
