#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"

// C++ counterpart of Java's `PolyhedralBoundedSolidTopologySummaryTest`.
namespace {

typedef PolyhedralBoundedSolidTestFixtures Fixtures;
typedef PolyhedralBoundedSolidTopologySummary Summary;

SolidPtr createCylinder(double radius, double height, double z)
{
    SolidPtr solid(PolyhedralBoundedSolidEulerConstructions
        ::createCircularLamina(0.0, 0.0, radius, 0.0, 24));
    Matrix4x4d sweep;
    sweep = sweep.translation(0.0, 0.0, height);
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid.get(), solid->findFace(1), sweep);
    if ( z != 0.0 ) {
        Matrix4x4d translation;
        translation = translation.translation(0.0, 0.0, z);
        PolyhedralBoundedSolidModeler::applyTransformation(solid.get(),
            translation);
    }
    return solid;
}

}

TEST(PolyhedralBoundedSolidTopologySummaryTest, given_box_when_summarized_then_itHasOneSphericalShell)
{
    // 1. Arrange
    SolidPtr box(Fixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));

    // Action
    Summary summary = Summary::from(box.get());

    // Assert
    ASSERT_EQ(1, summary.getShellCount());
    EXPECT_EQ(2, summary.getAdjustedEulerCharacteristic());
    EXPECT_TRUE(summary.isEveryFaceReachedExactlyOnce());
    EXPECT_EQ(0, summary.getInvalidEdgeAdjacencyCount());
    EXPECT_TRUE(summary.getShells().get(0).isClosedOrientableEulerCompatible());
}

TEST(PolyhedralBoundedSolidTopologySummaryTest, given_twoDisjointBoxes_when_summarized_then_eachShellHasChiTwo)
{
    // 1. Arrange
    SolidPair pair(Fixtures::createDisjointBoxPair());
    pair.first->merge(pair.second.get());

    // Action
    Summary summary = Summary::from(pair.first.get());

    // Assert
    ASSERT_EQ(2, summary.getShellCount());
    EXPECT_EQ(4, summary.getAdjustedEulerCharacteristic());
    EXPECT_EQ(2, summary.getShells().get(0).getAdjustedEulerCharacteristic());
    EXPECT_EQ(2, summary.getShells().get(1).getAdjustedEulerCharacteristic());
}

TEST(PolyhedralBoundedSolidTopologySummaryTest, given_throughTube_when_summarized_then_innerLoopsAdjustChiToZero)
{
    // 1. Arrange
    SolidPtr outer = createCylinder(2.0, 2.0, 0.0);
    SolidPtr cutter = createCylinder(1.0, 2.2, -0.1);
    SolidPtr tube(PolyhedralBoundedSolidModeler::setOp(outer.get(),
        cutter.get(), PolyhedralBoundedSolidModeler::SUBTRACT,
        false, true, false));
    bool hasFaceWithInnerLoop = false;

    // Action
    Summary summary = Summary::from(tube.get());

    // Assert
    for ( int i = 0; i < tube->getPolygonsList().size(); i++ ) {
        if ( tube->getPolygonsList().get(i)->getBoundariesList().size() > 1 ) {
            hasFaceWithInnerLoop = true;
        }
    }
    EXPECT_TRUE(hasFaceWithInnerLoop);
    ASSERT_EQ(1, summary.getShellCount());
    EXPECT_EQ(0, summary.getAdjustedEulerCharacteristic());
    EXPECT_EQ(0, summary.getShells().get(0).getAdjustedEulerCharacteristic());
    EXPECT_FALSE(summary.hasUniversalContradiction());
}

TEST(PolyhedralBoundedSolidTopologySummaryTest, given_duplicateFaceReference_when_summarized_then_reachabilityFails)
{
    // 1. Arrange
    SolidPtr box(Fixtures::createBoxSolid(1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
    box->getPolygonsList().add(box->getPolygonsList().get(0));

    // Action
    Summary summary = Summary::from(box.get());

    // Assert
    EXPECT_FALSE(summary.isEveryFaceReachedExactlyOnce());
    EXPECT_TRUE(summary.hasUniversalContradiction());

    // The solid releases each of its faces once
    box->getPolygonsList().remove(box->getPolygonsList().size() - 1);
}
