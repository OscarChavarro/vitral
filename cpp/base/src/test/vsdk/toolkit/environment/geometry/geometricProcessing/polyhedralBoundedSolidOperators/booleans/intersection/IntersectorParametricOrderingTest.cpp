#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"

/*
Deterministic order of the intersection curve: the same boolean operation on
identical pairs of solids gives structurally identical results.
C++ counterpart of Java's `IntersectorParametricOrderingTest`.
*/
typedef PolyhedralBoundedSolidTestFixtures Fixtures;

static SolidPtr operateOverlappingBoxes(int op)
{
    SolidPtr a(Fixtures::createBoxSolid(2.0, 2.0, 2.0, 0.0, 0.0, 0.0));
    SolidPtr b(Fixtures::createBoxSolid(2.0, 2.0, 2.0, 1.0, 0.0, 0.0));
    return SolidPtr(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), op,
        false));
}

static void expectSameStructureTwice(int op)
{
    // Action
    SolidPtr result1 = operateOverlappingBoxes(op);
    SolidPtr result2 = operateOverlappingBoxes(op);

    // Assert
    ASSERT_NE(nullptr, result1);
    ASSERT_NE(nullptr, result2);
    EXPECT_GT(result1->getPolygonsList().size(), 0);
    EXPECT_EQ(result1->getPolygonsList().size(), result2->getPolygonsList().size());
    EXPECT_EQ(result1->getEdgesList().size(), result2->getEdgesList().size());
    EXPECT_EQ(result1->getVerticesList().size(), result2->getVerticesList().size());
}

/**
A non-deterministic sort would sometimes pair null-edges from different
intersection chains, producing different face counts across runs.
*/
TEST(IntersectorParametricOrderingTest, given_overlappingBoxes_when_unionTwice_then_sameStructure)
{
    expectSameStructureTwice(PolyhedralBoundedSolidModeler::UNION);
}

/**
Same determinism check for subtraction, which has a different connect path
and is more sensitive to null-edge ordering in the chain traversal.
*/
TEST(IntersectorParametricOrderingTest, given_overlappingBoxes_when_subtractTwice_then_sameStructure)
{
    expectSameStructureTwice(PolyhedralBoundedSolidModeler::SUBTRACT);
}
