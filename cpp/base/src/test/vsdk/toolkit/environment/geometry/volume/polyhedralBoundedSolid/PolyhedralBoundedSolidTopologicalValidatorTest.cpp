#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.h"

/*
Checks half-edge topology invariants for valid and intentionally damaged
bounded solids.

Traceability: [MANT1988] Ch. 10.2-10.4, especially the solid, face,
loop, edge, half-edge, and vertex incidence structure.
C++ counterpart of Java's `PolyhedralBoundedSolidTopologicalValidatorTest`.
*/
typedef _PolyhedralBoundedSolidTopologicalValidator Validator;

static SolidPtr createUnitBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

TEST(PolyhedralBoundedSolidTopologicalValidatorTest, given_validBoxSolid_when_validateTopologicalIntegrity_then_returnsTrue)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();

    // Action
    bool result = Validator::validateTopologicalIntegrity(solid.get());

    // Assert
    EXPECT_TRUE(result);
}

TEST(PolyhedralBoundedSolidTopologicalValidatorTest, given_edgeWithMissingHalfEdge_when_validateTopologicalIntegrity_then_returnsFalse)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    solid->getEdgesList().get(0)->setLeftHalf(nullptr);

    // Action
    bool result = Validator::validateTopologicalIntegrity(solid.get());

    // Assert
    EXPECT_FALSE(result);
}
