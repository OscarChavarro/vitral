#include <cmath>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinTestScene.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuitySegment.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/DiscontinuityTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/OccluderIndex.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/discontinuities/ShadowRegions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/planarPolygonClipper/PlanarPolygonClipper.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygon.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/geometry/SourcePolygonBuilder.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/solver/WorkerScratch.h"

/**
The location of the shadow regions and of the discontinuity segments on a
floor, on scenes whose umbra and penumbra are known by similar triangles.
*/
namespace {

/** Makes the source polygons of the emitters and locates the discontinuities of the mesh 0 */
int
locate(GalerkinTestScene *scene, bool withEvents) {
    scene->buildMeshes();
    for ( int i = 0; i < scene->getMeshes().size(); i++ ) {
        if ( scene->getFaces().isLightSource(i) ) {
            scene->getMeshes().get(i)->setSourceLevel(1);
        }
    }
    java::ArrayList<SourcePolygon *> sources;
    SourcePolygonBuilder::build(&scene->getMeshes(), 1, &sources);
    const OccluderIndex index(&scene->getMeshes());
    WorkerScratch scratch(scene->getVisibility());
    DiscontinuityLocator::locate(
        scene->getMeshes().get(0), &scene->getMeshes(), &sources, &index, withEvents, scratch.getClipper());
    const int numberOfSources = static_cast<int>(sources.size());
    for ( int i = 0; i < sources.size(); i++ ) {
        delete sources.get(i);
    }
    return numberOfSources;
}

/** The class of a point of the plane z = 0 in the regions of the source 0 on the mesh 0 */
ShadowRegions::Visibility
classify(GalerkinTestScene *scene, double x, double y) {
    const PatchMesh *mesh = scene->getMeshes().get(0);
    return mesh->getDiscontinuities().getRegions(0)->classify(
        mesh->getFrame().toPlane(Vector3Dd(x, y, 0)), 1.0e-6);
}

/** The end of a segment of the mesh 0, in space */
Vector3Dd
endOf(GalerkinTestScene *scene, int segment, bool last) {
    const PatchMesh *mesh = scene->getMeshes().get(0);
    const DiscontinuitySegment &s = mesh->getDiscontinuities().getSegment(segment);
    return mesh->getFrame().toSpace(last ? s.getEnd() : s.getStart());
}

} // namespace

TEST(DiscontinuityLocatorTest, theShadowOfASquareUnderASquareLight) {
    // Arrange: from a point L of the light at z = 2, a point O at z = 1 falls on 2 O - L:
    // the penumbra is [-1, 2] x [-1, 2] and the umbra [0, 1] x [0, 1]
    GalerkinTestScene scene;
    scene.addFloor(-2, -2, 0, 5, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.addFloor(0, 0, 1, 1, 0.5, 0);

    // Act
    const int numberOfSources = locate(&scene, true);

    // Assert
    ASSERT_EQ(1, numberOfSources);
    for ( int i = 0; i < 10; i++ ) {
        for ( int j = 0; j < 10; j++ ) {
            const double x = -1.75 + 0.5 * i;
            const double y = -1.75 + 0.5 * j;
            const bool umbra = x > 0 && x < 1 && y > 0 && y < 1;
            const bool penumbra = x > -1 && x < 2 && y > -1 && y < 2;
            const ShadowRegions::Visibility found = classify(&scene, x, y);
            EXPECT_TRUE(found == (umbra ? ShadowRegions::Visibility::OCCLUDED
                : (penumbra ? ShadowRegions::Visibility::PARTIAL : ShadowRegions::Visibility::VISIBLE)));
        }
    }
}

TEST(DiscontinuityLocatorTest, theEventsOfASquareUnderASquareLight) {
    // Arrange: every edge of the shadows of the four source vertices and of the four
    // occluder vertices lies on a line x or y = -1, 0, 1 or 2
    GalerkinTestScene scene;
    scene.addFloor(-2, -2, 0, 5, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.addFloor(0, 0, 1, 1, 0.5, 0);

    // Act
    locate(&scene, true);

    // Assert: one merged segment over each line
    const DiscontinuityTable &table = scene.getMeshes().get(0)->getDiscontinuities();
    EXPECT_EQ(8, table.getNumberOfSegments());
    EXPECT_EQ(0, table.getUnclassifiedPairs());
    for ( int i = 0; i < table.getNumberOfSegments(); i++ ) {
        const Vector3Dd a = endOf(&scene, i, false);
        const Vector3Dd b = endOf(&scene, i, true);
        EXPECT_NEAR(3.0, a.distance(b), 1.0e-5);
        const double fixed = std::abs(a.x() - b.x()) < 1.0e-5 ? a.x() : a.y();
        EXPECT_NEAR(std::floor(fixed + 0.5), fixed, 1.0e-5);
        EXPECT_FALSE(table.getSegment(i).getType() == DiscontinuitySegment::Type::D0);
        EXPECT_EQ(0, table.getSegment(i).getSource());
        EXPECT_EQ(1, table.getSegment(i).getLevel());
        if ( i > 0 ) {
            EXPECT_TRUE(table.getSegment(i - 1).compareTo(table.getSegment(i)) < 0);
        }
    }
}

TEST(DiscontinuityLocatorTest, aSmallOccluderHasNoUmbra) {
    // Arrange: an occluder of half the side of the light, halfway: the umbra is a point
    GalerkinTestScene scene;
    scene.addFloor(-2, -2, 0, 5, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.addFloor(0.3, 0.3, 1, 0.4, 0.5, 0);

    // Act
    locate(&scene, true);

    // Assert: the penumbra is [-0.4, 1.4]
    EXPECT_TRUE(classify(&scene, 0.5, 0.5) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(classify(&scene, 1.35, 1.35) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(classify(&scene, 1.45, 0.5) == ShadowRegions::Visibility::VISIBLE);
    EXPECT_FALSE(PlanarPolygonClipper::hasArea(*scene.getMeshes().get(0)->getDiscontinuities().getRegions(0)->getUmbra()));
}

TEST(DiscontinuityLocatorTest, twoOccludersMakeOneRegion) {
    // Arrange: two halves of the unit square, not in the order of space
    GalerkinTestScene scene;
    scene.addFloor(-2, -2, 0, 5, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.addRectangle(Vector3Dd(0.5, 0, 1), Vector3Dd(0.5, 0, 0), Vector3Dd(0, 1, 0), 0.5, 0);
    scene.addRectangle(Vector3Dd(0, 0, 1), Vector3Dd(0.5, 0, 0), Vector3Dd(0, 1, 0), 0.5, 0);

    // Act
    locate(&scene, true);

    // Assert: as one square
    EXPECT_TRUE(classify(&scene, 0.5, 0.5) == ShadowRegions::Visibility::OCCLUDED);
    EXPECT_TRUE(classify(&scene, 0.1, 0.9) == ShadowRegions::Visibility::OCCLUDED);
    EXPECT_TRUE(classify(&scene, 1.5, 0.5) == ShadowRegions::Visibility::PARTIAL);
    EXPECT_TRUE(classify(&scene, -1.5, 0.5) == ShadowRegions::Visibility::VISIBLE);
}

TEST(DiscontinuityLocatorTest, patchesThatCastNoShadowOnTheReceiverAreNoOccluders) {
    // Arrange: beside the shaft, over the light, under the floor, in the plane of the light,
    // and between but looking down (its back is transparent)
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    scene.addFloor(1.5, 1.5, 1, 1, 0.5, 0);
    scene.addFloor(0, 0, 3, 1, 0.5, 0);
    scene.addFloor(0, 0, -1, 1, 0.5, 0);
    scene.addCeiling(1, 0, 2, 1, 0.5, 0);
    scene.addCeiling(0, 0, 1, 1, 0.5, 0);

    // Act
    locate(&scene, true);

    // Assert
    const DiscontinuityTable &table = scene.getMeshes().get(0)->getDiscontinuities();
    EXPECT_TRUE(table.getRegions(0) == nullptr);
    EXPECT_EQ(0, table.getNumberOfSegments());
}

TEST(DiscontinuityLocatorTest, aSourceThatDoesNotFaceTheReceiverHasNoRegions) {
    // Arrange: a light that looks up, and one under the floor
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addFloor(0, 0, 2, 1, 0, 1);
    scene.addFloor(0, 0, -2, 1, 0, 1);
    scene.addFloor(0, 0, 1, 1, 0.5, 0);

    // Act
    const int numberOfSources = locate(&scene, true);

    // Assert
    EXPECT_EQ(2, numberOfSources);
    EXPECT_TRUE(scene.getMeshes().get(0)->getDiscontinuities().getRegions(0) == nullptr);
    EXPECT_TRUE(scene.getMeshes().get(0)->getDiscontinuities().getRegions(1) == nullptr);
}

TEST(DiscontinuityLocatorTest, aLightDoesNotShadowItself) {
    // Arrange: the receiver is the light
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 1);
    scene.addFloor(0.2, 0.2, 1, 0.5, 0.5, 0);

    // Act
    locate(&scene, true);

    // Assert
    EXPECT_TRUE(scene.getMeshes().get(0)->getDiscontinuities().getRegions(0) == nullptr);
}

TEST(DiscontinuityLocatorTest, tooManyOccludersLeaveThePairToTheShadowRays) {
    // Arrange: 144 squares between the light and the floor
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 1, 0.5, 0);
    scene.addCeiling(0, 0, 2, 1, 0, 1);
    for ( int i = 0; i < 144; i++ ) {
        scene.addFloor((i % 12) / 12.0, (i / 12) / 12.0, 1, 0.05, 0.5, 0);
    }

    // Act
    locate(&scene, true);

    // Assert
    const DiscontinuityTable &table = scene.getMeshes().get(0)->getDiscontinuities();
    EXPECT_EQ(1, table.getUnclassifiedPairs(DiscontinuityTable::UnclassifiedCause::TOO_MANY_OCCLUDERS));
    EXPECT_FALSE(table.getRegions(0)->isClassified());
    EXPECT_EQ(0, table.getNumberOfSegments());
}

TEST(DiscontinuityLocatorTest, aWallOnTheFloorLeavesAContactLine) {
    // Arrange: walls that stand on the floor, cross it, hang under it and touch it at one point,
    // and a coplanar floor
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 4, 0.5, 0);
    scene.addRectangle(Vector3Dd(1, 1, 0), Vector3Dd(0, 2, 0), Vector3Dd(0, 0, 1), 0.5, 0);
    scene.addRectangle(Vector3Dd(2, 1, -1), Vector3Dd(0, 0.5, 0), Vector3Dd(0, 0, 3), 0.5, 0);
    scene.addRectangle(Vector3Dd(3, 1, -1), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 0.5, 0);
    scene.addTriangle(Vector3Dd(3.5, 1, 0), Vector3Dd(3.5, 2, 1), Vector3Dd(3.5, 0, 1), 0.5, 0);
    scene.addFloor(1, 1, 0, 1, 0.5, 0);

    // Act
    locate(&scene, false);

    // Assert
    const DiscontinuityTable &table = scene.getMeshes().get(0)->getDiscontinuities();
    ASSERT_EQ(2, table.getNumberOfSegments());
    for ( int i = 0; i < 2; i++ ) {
        const Vector3Dd a = endOf(&scene, i, false);
        const Vector3Dd b = endOf(&scene, i, true);
        EXPECT_TRUE(table.getSegment(i).getType() == DiscontinuitySegment::Type::D0);
        EXPECT_EQ(0, table.getSegment(i).getLevel());
        EXPECT_EQ(-1, table.getSegment(i).getSource());
        EXPECT_EQ(i + 1, table.getSegment(i).getGenerator());
        EXPECT_NEAR(1.0 + i, a.x(), 1.0e-9);
        EXPECT_NEAR(1.0 + i, b.x(), 1.0e-9);
        EXPECT_NEAR(i == 0 ? 2.0 : 0.5, a.distance(b), 1.0e-9);
    }
}

TEST(DiscontinuityLocatorTest, collinearContactLinesAreMergedAndTheBoundaryOnesDropped) {
    // Arrange: two walls that overlap in [1.5, 2], one apart on the same line, and one on the floor's edge
    GalerkinTestScene scene;
    scene.addFloor(0, 0, 0, 4, 0.5, 0);
    scene.addRectangle(Vector3Dd(1, 0.5, 0), Vector3Dd(0, 1.5, 0), Vector3Dd(0, 0, 1), 0.5, 0);
    scene.addRectangle(Vector3Dd(1, 3, 0), Vector3Dd(0, 0.5, 0), Vector3Dd(0, 0, 1), 0.5, 0);
    scene.addRectangle(Vector3Dd(1, 1.5, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 0.5, 0);
    scene.addRectangle(Vector3Dd(4, 1, 0), Vector3Dd(0, 1, 0), Vector3Dd(0, 0, 1), 0.5, 0);

    // Act
    locate(&scene, false);

    // Assert: [0.5, 2.5] of the walls 1 and 3, and [3, 3.5] of the wall 2
    const DiscontinuityTable &table = scene.getMeshes().get(0)->getDiscontinuities();
    ASSERT_EQ(2, table.getNumberOfSegments());
    EXPECT_EQ(1, table.getSegment(0).getGenerator());
    EXPECT_EQ(2, table.getSegment(1).getGenerator());
    EXPECT_NEAR(2.0, endOf(&scene, 0, false).distance(endOf(&scene, 0, true)), 1.0e-9);
    EXPECT_NEAR(0.5, endOf(&scene, 1, false).distance(endOf(&scene, 1, true)), 1.0e-9);
}
