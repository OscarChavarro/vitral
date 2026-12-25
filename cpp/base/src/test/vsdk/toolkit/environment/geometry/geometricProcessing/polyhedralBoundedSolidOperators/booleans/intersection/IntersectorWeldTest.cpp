#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"

/*
The generate stage makes one vertex of each contact, so the result of an
operation has no two vertices at the same position (within bigEpsilon).
C++ counterpart of Java's `IntersectorWeldTest`.
*/
static void expectNoCoincidentVertices(int op)
{
    // 1. Arrange
    SolidPtr a(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        2.0, 2.0, 2.0, 0.0, 0.0, 0.0));
    SolidPtr b(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        2.0, 2.0, 2.0, 1.0, 0.0, 0.0));
    java::String msg;

    // Action
    SolidPtr result(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), op,
        false));

    // Assert
    ASSERT_NE(nullptr, result);
    EXPECT_GT(result->getVerticesList().size(), 0);
    EXPECT_TRUE(PolyhedralBoundedSolidGeometricValidator
        ::validateNoCoincidentVertices(result.get(),
            PolyhedralBoundedSolidNumericPolicy::forSolid(result.get()), &msg))
        << msg.c_str();
}

TEST(IntersectorWeldTest, given_overlappingBoxes_when_union_then_resultHasNoCoincidentVertices)
{
    expectNoCoincidentVertices(PolyhedralBoundedSolidModeler::UNION);
}

TEST(IntersectorWeldTest, given_overlappingBoxes_when_subtract_then_resultHasNoCoincidentVertices)
{
    expectNoCoincidentVertices(PolyhedralBoundedSolidModeler::SUBTRACT);
}
