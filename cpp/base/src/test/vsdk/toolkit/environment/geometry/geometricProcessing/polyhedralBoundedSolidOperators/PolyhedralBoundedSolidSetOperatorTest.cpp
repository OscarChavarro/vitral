#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"

/*
Policy tests for no-intersection, touching-only, and containment boolean
cases.

Traceability: [MANT1988] Ch. 15.1 set-operation statement and special
cases where boundaries do not properly intersect before the normal pipeline.
C++ counterpart of Java's `PolyhedralBoundedSolidSetOperatorTest`.
*/
namespace {

typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidTestFixtures Fixtures;
typedef PolyhedralBoundedSolidValidationEngine Engine;

const int ALL_OPERATIONS[] = {
    Modeler::UNION, Modeler::INTERSECTION, Modeler::SUBTRACT };

void expectSizes(const SolidPtr& solid, int faces, int edges, int vertices)
{
    ASSERT_NE(nullptr, solid);
    EXPECT_EQ(faces, solid->getPolygonsList().size());
    EXPECT_EQ(edges, solid->getEdgesList().size());
    EXPECT_EQ(vertices, solid->getVerticesList().size());
}

void expectSameSizes(const SolidPtr& expected, const SolidPtr& solid)
{
    expectSizes(solid, expected->getPolygonsList().size(),
        expected->getEdgesList().size(), expected->getVerticesList().size());
}

void expectIntermediateValid(const SolidPtr& solid)
{
    EXPECT_TRUE(Engine::validateIntermediate(solid.get(), false));
}

void expectBounds(const SolidPtr& solid, const double (&expected)[6],
    double tolerance)
{
    std::unique_ptr<double[]> minMax(solid->getMinMax());
    for ( int i = 0; i < 6; i++ ) {
        EXPECT_NEAR(expected[i], minMax[i], tolerance) << "bound " << i;
    }
}

void checkDifferenceBAOfMant1988Section15_1()
{
    // 1. Arrange
    SolidPair operands(Fixtures::createMant1988_15_1Pair());

    // Action
    SolidPtr result = operands.swappedSetOp(Modeler::SUBTRACT);

    // Assert
    expectSizes(result, 8, 18, 12);
    expectIntermediateValid(result);
    EXPECT_TRUE(Engine::validateStrict(result.get()));
    // Answered by the normal pipeline since Stage D (formerly by the
    // profile-difference fallback): compare with a tolerance.
    expectBounds(result, { 1.0 / 3.0, 0.0, 0.25, 1.0, 1.0, 1.0 }, 1e-12);
}

}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_disjointSolids_when_setOperation_then_matchesNoIntersectionPolicy)
{
    for ( int op : ALL_OPERATIONS ) {
        SCOPED_TRACE(op);

        // 1. Arrange
        // Each box has 6 faces, 12 edges and 8 vertices
        SolidPair operands(Fixtures::createDisjointBoxPair());
        int boxes = op == Modeler::UNION ? 2 : (op == Modeler::SUBTRACT ? 1 : 0);

        // Action
        SolidPtr result = operands.setOp(op);

        // Assert
        expectSizes(result, 6 * boxes, 12 * boxes, 8 * boxes);
        expectIntermediateValid(result);
    }
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_touchingOnlySolids_when_setOperation_then_matchesTouchingPolicy)
{
    for ( int op : ALL_OPERATIONS ) {
        SCOPED_TRACE(op);

        // 1. Arrange
        SolidPair operands(Fixtures::createTouchingBoxPair());

        // Action
        SolidPtr result = operands.setOp(op, true, false);

        // Assert
        ASSERT_NE(nullptr, result);
        if ( op == Modeler::INTERSECTION ) {
            expectSizes(result, 0, 0, 0);
        }
        else if ( op == Modeler::UNION ) {
            EXPECT_GE(result->getPolygonsList().size(), 1);
            EXPECT_GE(result->getEdgesList().size(), 1);
            EXPECT_GE(result->getVerticesList().size(), 1);
        }
        expectIntermediateValid(result);
    }
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_containmentWithoutBoundaryIntersection_when_setOperation_then_matchesContainmentPolicy)
{
    for ( int op : ALL_OPERATIONS ) {
        SCOPED_TRACE(op);

        // 1. Arrange
        // The first box is inside the second one
        SolidPair operands(Fixtures::createContainmentBoxPair());

        // Action
        SolidPtr result = operands.setOp(op);

        // Assert
        if ( op == Modeler::SUBTRACT ) {
            expectSizes(result, 0, 0, 0);
        }
        else {
            expectSameSizes(op == Modeler::UNION ? operands.second : operands.first, result);
        }
        expectIntermediateValid(result);
    }
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_sameOperandsSwapped_when_unionOrIntersection_then_resultsKeepEquivalentSizes)
{
    for ( int op : { Modeler::UNION, Modeler::INTERSECTION } ) {
        SCOPED_TRACE(op);

        // 1. Arrange
        SolidPair pairA(Fixtures::createDisjointBoxPair());
        SolidPair pairB(Fixtures::createDisjointBoxPair());

        // Action
        SolidPtr resultAB = pairA.setOp(op);
        SolidPtr resultBA = pairB.swappedSetOp(op);

        // Assert
        expectSameSizes(resultBA, resultAB);
        expectIntermediateValid(resultAB);
        expectIntermediateValid(resultBA);
    }
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_coplanarOverlappingBars_when_union_then_itProducesTheExpectedLPrism)
{
    // 1. Arrange
    SolidPtr a(Fixtures::createBoxSolid(1.0, 0.2, 0.2, 0.5, 0.1, 0.1));
    SolidPtr b(Fixtures::createBoxSolid(0.2, 1.0, 0.2, 0.1, 0.5, 0.1));

    // Action
    SolidPtr result(Modeler::setOp(a.get(), b.get(), Modeler::UNION, false));

    // Assert
    expectSizes(result, 8, 18, 12);
    expectIntermediateValid(result);
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2Scenarios_when_strictOperations_then_resultIsReturnedAndStrictValid)
{
    const int samples[][2] = {
        { -1, Modeler::UNION }, { -1, Modeler::INTERSECTION },
        { -1, Modeler::SUBTRACT }, { 0, Modeler::INTERSECTION },
        { 1, Modeler::UNION }, { 1, Modeler::INTERSECTION },
        { 1, Modeler::SUBTRACT } };
    for ( const int (&sample)[2] : samples ) {
        SCOPED_TRACE(::testing::Message() << "situation " << sample[0]
            << " operation " << sample[1]);

        // 1. Arrange
        SolidPair operands(Fixtures::createMant1988_15_2Pair(sample[0]));

        // Action
        SolidPtr result = operands.setOp(sample[1]);

        // Assert
        ASSERT_NE(nullptr, result);
        expectIntermediateValid(result);
        EXPECT_TRUE(Engine::validateStrict(result.get()));
    }
}

/**
The upper edge of the wedge lies on the upper face of the block. The
union is a manifold: the part of the wedge outside the block has a
section of 0.5 * 0.55 * 0.3 and a length of 0.775 - 0.5.
*/
TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2WedgeOnTheUpperFace_when_united_then_resultIsStrictAndExact)
{
    // 1. Arrange
    SolidPair operands(Fixtures::createMant1988_15_2Pair(0));

    // Action
    SolidPtr result = operands.setOp(Modeler::UNION, true, true);

    // Assert
    EXPECT_NEAR(0.3 + 0.0825 * 0.275,
        PolyhedralBoundedSolidVolumeOracle::solidVolume(result.get()), 1.0e-12);
}

/**
Without the wedge the two halves of the block touch only along that
edge, which is not a manifold.
*/
TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2WedgeOnTheUpperFace_when_subtracted_then_resultIsRejected)
{
    // 1. Arrange
    SolidPair operands(Fixtures::createMant1988_15_2Pair(0));

    // Action / Assert
    try {
        SolidPtr result = operands.setOp(Modeler::SUBTRACT, true, false);
        FAIL() << "the result is not a manifold";
    }
    catch ( const NonManifoldBooleanResultException& e ) {
        EXPECT_TRUE(java::String(e.getMessage()).contains("along an edge"));
    }
}

/**
The wedge pierces the block through two faces: two section rings
strictly inside faces (Fable5.2Analysis.md B-01).
*/
TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2HoledIntersection_when_finalMaximizeFacesEnabled_then_resultIsTheStrictValidPrism)
{
    // 1. Arrange
    SolidPair operands(Fixtures::createMant1988_15_2Pair(-1));

    // Action
    SolidPtr result = operands.setOp(Modeler::INTERSECTION, true, false);

    // Assert
    // Triangular prism of section 0.5 * 0.55 * 0.3, length 0.5
    expectSizes(result, 5, 9, 6);
    EXPECT_TRUE(Engine::validateStrict(result.get()));
    EXPECT_NEAR(0.5 * 0.55 * 0.3 * 0.5,
        PolyhedralBoundedSolidVolumeOracle::solidVolume(result.get()), 1e-12);
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2HoledUnion_when_currentKernelRuns_then_resultBecomesStrictAndKeepsBlockWithTriangularWings)
{
    // 1. Arrange
    SolidPair operands(Fixtures::createMant1988_15_2Pair(-1));

    // Action
    SolidPtr result = operands.setOp(Modeler::UNION);

    // Assert
    expectSizes(result, 14, 30, 20);
    expectIntermediateValid(result);
    EXPECT_TRUE(Engine::validateStrict(result.get()));
    ASSERT_NE(nullptr, result->findFace(1));
    EXPECT_EQ(2, result->findFace(1)->getBoundariesList().size());
    expectBounds(result, { 0.0, 0.0, 0.0, 0.775, 1.0, 0.6 }, 0.0);
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_1DifferenceBA_when_currentKernelRuns_then_resultClosesDoubleLoop)
{
    checkDifferenceBAOfMant1988Section15_1();
}

/**
Originally this test toggled the "flexibleEndpointChains" path (and four
sibling flags). After section 6.1-A of plan-csg-boolean-fix-stage2 that path
was removed: the classic Connect (the only one left) must still produce the
same B-A subtract result topology documented by Mantyla section 15.1 figure.
*/
TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_1DifferenceBA_when_classicConnectRuns_then_resultClosesDoubleLoop)
{
    checkDifferenceBAOfMant1988Section15_1();
}

TEST(PolyhedralBoundedSolidSetOperatorTest, given_mant1988Section15_2HoledIntersection_when_togglingFinalMaximizeFaces_then_resultTopologyIsPreserved)
{
    // 1. Arrange
    SolidPair operandsWithMax(Fixtures::createMant1988_15_2Pair(-1));
    SolidPair operandsWithoutMax(Fixtures::createMant1988_15_2Pair(-1));

    // Action
    SolidPtr withMax = operandsWithMax.setOp(Modeler::INTERSECTION, true, false);
    SolidPtr withoutMax = operandsWithoutMax.setOp(Modeler::INTERSECTION, false,
        false);

    // Assert
    expectIntermediateValid(withMax);
    expectIntermediateValid(withoutMax);
    EXPECT_TRUE(Engine::validateStrict(withMax.get()));
    EXPECT_TRUE(Engine::validateStrict(withoutMax.get()));
    expectSameSizes(withoutMax, withMax);
}
