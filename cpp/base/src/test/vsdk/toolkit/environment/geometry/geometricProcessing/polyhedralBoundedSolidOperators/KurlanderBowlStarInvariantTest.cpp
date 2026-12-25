#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Protected invariant (see `KurlanderBowlFixPlan.md` section 4-ter): every
Kurlander star motif (indices 0..19), subtracted from the bowl, must produce a
valid, non-empty, correctly-oriented solid. The moon motifs (indices 20..39)
are covered by `KurlanderMotif4OperationMatrixTest`.
C++ counterpart of Java's `KurlanderBowlStarInvariantTest`.
*/
class KurlanderBowlStarInvariantTest : public ::testing::TestWithParam<int>
{
};

TEST_P(KurlanderBowlStarInvariantTest, given_kurlanderBowlAndStar_when_subtracting_then_resultIsValidNonEmptyAndOriented)
{
    // 1. Arrange
    SolidPair operands(
        CsgKurlanderBowlFixture::createBowlAndFirstStarOperands(GetParam()));
    java::String orientationMessage;

    // Action
    SolidPtr result = operands.setOp(PolyhedralBoundedSolidModeler::SUBTRACT);

    // Assert
    ASSERT_NE(nullptr, result);
    EXPECT_GT(result->getPolygonsList().size(), 0);
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        result.get(), false));
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator
        ::validateConsistentFaceOrientations(result.get(), &orientationMessage))
        << orientationMessage.c_str();
}

INSTANTIATE_TEST_SUITE_P(Stars, KurlanderBowlStarInvariantTest,
    ::testing::Range(0, 20));
