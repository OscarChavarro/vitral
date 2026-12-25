#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

// C++ counterpart of Java's `PolyhedralBoundedSolidStrictSetOpTest`.
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidValidationEngine Engine;

TEST(PolyhedralBoundedSolidStrictSetOpTest, given_defaultOverloadAndExplicitTrue_when_run_then_resultsAreEquivalent)
{
    // 1. Arrange
    Engine::resetStrictValidationInvocationCount();
    SolidPair oldOperands(PolyhedralBoundedSolidTestFixtures::createDisjointBoxPair());
    SolidPair explicitTrueOperands(PolyhedralBoundedSolidTestFixtures::createDisjointBoxPair());

    // Action
    SolidPtr oldResult(Modeler::setOp(oldOperands.first.get(), oldOperands.second.get(),
        Modeler::UNION, false, true));
    SolidPtr explicitTrueResult(Modeler::setOp(explicitTrueOperands.first.get(),
        explicitTrueOperands.second.get(), Modeler::UNION, false, true, true));

    // Assert
    EXPECT_EQ(2, Engine::getStrictValidationInvocationCount());
    EXPECT_EQ(oldResult->getPolygonsList().size(),
        explicitTrueResult->getPolygonsList().size());
    EXPECT_EQ(oldResult->getEdgesList().size(),
        explicitTrueResult->getEdgesList().size());
    EXPECT_EQ(oldResult->getVerticesList().size(),
        explicitTrueResult->getVerticesList().size());
    std::unique_ptr<double[]> oldBounds(oldResult->getMinMax());
    std::unique_ptr<double[]> newBounds(explicitTrueResult->getMinMax());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_EQ(oldBounds[i], newBounds[i]) << "bound " << i;
    }
}

TEST(PolyhedralBoundedSolidStrictSetOpTest, given_validDisjointPreflight_when_strictEnabled_then_resultReturns)
{
    // 1. Arrange
    Engine::resetStrictValidationInvocationCount();
    SolidPair operands(PolyhedralBoundedSolidTestFixtures::createDisjointBoxPair());

    // Action
    SolidPtr result = operands.setOp(Modeler::UNION, true, true);

    // Assert
    ASSERT_NE(nullptr, result);
    EXPECT_EQ(12, result->getPolygonsList().size());
    EXPECT_EQ(1, Engine::getStrictValidationInvocationCount());
}
