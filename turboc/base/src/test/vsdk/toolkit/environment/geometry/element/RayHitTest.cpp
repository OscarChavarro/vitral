#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationTestData.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"

// The identity of a hit (P1 of the shared memory plan): the hit carries its
// triangle, so two queries over one mesh never see each other's result.
TEST(RayHitTest, CarriesTheHitPrimitive) {
    // 1. Arrange
    TriangleMesh mesh;
    ArrayList<double> positions;
    ArrayList<int> indexes;
    buildGrid(10, positions, indexes);
    mesh.getVertexPositions() = positions;
    mesh.getTriangleIndexes() = indexes;
    mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    const Ray first(Vector3Dd(0.31, -0.27, 2), Vector3Dd(0, 0, -1));
    const Ray second(Vector3Dd(-0.83, 0.71, 2), Vector3Dd(0, 0, -1));
    RayHit firstHit;
    RayHit secondHit;

    // Action
    RayHit fresh;

    // Assert
    EXPECT_EQ(-1, fresh.getMeshIndex());
    EXPECT_EQ(-1, fresh.getTriangleIndex());

    // Action
    const BOOLEAN firstFound = mesh.doIntersectionFirstHit(first, &firstHit);
    const BOOLEAN secondFound = mesh.doIntersectionFirstHit(second, &secondHit);

    // Assert
    ASSERT_TRUE(firstFound);
    ASSERT_TRUE(secondFound);
    EXPECT_GE(firstHit.getTriangleIndex(), 0);
    EXPECT_GE(secondHit.getTriangleIndex(), 0);
    EXPECT_NE(firstHit.getTriangleIndex(), secondHit.getTriangleIndex());
    EXPECT_EQ(-1, firstHit.getMeshIndex());  // a mesh is not a group member

    // Action
    // The second query left the first result as it was
    RayHit again;
    const BOOLEAN foundAgain = mesh.doIntersectionFirstHit(first, &again);

    // Assert
    ASSERT_TRUE(foundAgain);
    EXPECT_EQ(firstHit.getTriangleIndex(), again.getTriangleIndex());

    // Action
    RayHit copy;
    copy.clone(firstHit);

    // Assert
    EXPECT_EQ(firstHit.getTriangleIndex(), copy.getTriangleIndex());

    // Action
    copy.resetForDistanceOnly();

    // Assert
    EXPECT_EQ(-1, copy.getTriangleIndex());

    // Action
    again.clear();

    // Assert
    EXPECT_EQ(-1, again.getTriangleIndex());

    // Action
    const Ray miss(Vector3Dd(50, 50, 2), Vector3Dd(0, 0, -1));
    const BOOLEAN missFound = mesh.doIntersectionFirstHit(miss, &firstHit);

    // Assert
    ASSERT_FALSE(missFound);
    EXPECT_EQ(-1, firstHit.getTriangleIndex());
}

// P1b of the shared memory plan: with the primitive of the first-hit query in
// the RayHit, doExtraInformation tests only that triangle of that mesh and
// gives the data of the full search, bit for bit; a primitive it can not use
// (out of range) makes it search again.
TEST(RayHitTest, KnownPrimitiveGivesTheSameSurfaceData) {
    // 1. Arrange
    TriangleMeshGroup group;
    for (int m = 0; m < 60; m++) {
        ArrayList<double> positions;
        ArrayList<int> indexes;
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
        mesh.prepareAccelerationStructure(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);
        group.addMesh(mesh);
    }
    group.prepareAccelerationStructures(TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    TriangleAccelerationTestRandom random(11);
    int hits = 0;
    for (int k = 0; k < 2000; k++) {
        const Ray ray = randomRay(random, k);
        RayHit first;
        if (!group.doIntersectionFirstHit(ray, &first)) continue;
        ASSERT_TRUE(first.getRay() != 0);
        const double t = first.getRay()->getT();

        // Action
        RayHit searched;
        group.doExtraInformation(ray, t, &searched);
        RayHit known;
        known.setMeshIndex(first.getMeshIndex());
        known.setTriangleIndex(first.getTriangleIndex());
        group.doExtraInformation(ray, t, &known);
        RayHit unusable;
        unusable.setMeshIndex(first.getMeshIndex());
        unusable.setTriangleIndex(1000000);
        group.doExtraInformation(ray, t, &unusable);

        // Assert
        ASSERT_TRUE(searched.getRay() != 0);
        hits++;
        const RayHit* others[2] = { &known, &unusable };
        for (int o = 0; o < 2; o++) {
            const RayHit& other = *others[o];
            ASSERT_TRUE(other.getRay() != 0);
            EXPECT_EQ(searched.getMeshIndex(), other.getMeshIndex());
            EXPECT_EQ(searched.getTriangleIndex(), other.getTriangleIndex());
            EXPECT_EQ(searched.getRay()->getT(), other.getRay()->getT());
            EXPECT_EQ(searched.getPoint(), other.getPoint());
            EXPECT_EQ(searched.getNormal(), other.getNormal());
            EXPECT_EQ(searched.getTangent(), other.getTangent());
            EXPECT_EQ(searched.getU(), other.getU());
            EXPECT_EQ(searched.getV(), other.getV());
            EXPECT_EQ(searched.getMaterialIndex(), other.getMaterialIndex());
        }
        EXPECT_EQ(first.getMeshIndex(), searched.getMeshIndex());
        EXPECT_EQ(first.getTriangleIndex(), searched.getTriangleIndex());
    }
    EXPECT_GT(hits, 300);
}

VITRAL_TEST_MAIN()
