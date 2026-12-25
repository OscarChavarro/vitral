#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Regression guard for the 40-motif Kurlander bowl sweep: each motif (20 stars +
20 moons) is individually subtracted from a fresh bowl, and the result must be
a valid solid, different from the bowl and without inverted faces.
C++ counterpart of Java's `KurlanderBowlMotifSweepRegressionTest`, which counts
the motifs and asks for the 40; here each one is a case, so that they run in
parallel and a failure names its motif.
*/
class KurlanderBowlMotifSweepRegressionTest : public ::testing::TestWithParam<int>
{
};

TEST_P(KurlanderBowlMotifSweepRegressionTest, given_kurlanderBowlAndAllSingleMotifs_when_subtracting_then_sweepResultsMeetMinimumThresholds)
{
    // 1. Arrange
    SolidPair operands(
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(GetParam()));
    int originalBowlFaces = operands.first->getPolygonsList().size();
    java::String orientationMessage;

    // Action
    SolidPtr result = operands.setOp(PolyhedralBoundedSolidModeler::SUBTRACT);

    // Assert
    ASSERT_NE(nullptr, result);
    EXPECT_NE(0, result->getPolygonsList().size());
    EXPECT_NE(originalBowlFaces, result->getPolygonsList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        result.get(), false));
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator
        ::validateConsistentFaceOrientations(result.get(), &orientationMessage))
        << orientationMessage.c_str();
}

INSTANTIATE_TEST_SUITE_P(Motifs, KurlanderBowlMotifSweepRegressionTest,
    ::testing::Range(0, CsgKurlanderBowlFixture::getSingleMotifCount()));
