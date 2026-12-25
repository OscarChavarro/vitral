#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_GeometricStrictLoopsStrategy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.h"

/*
Covers intermediate and strict validation policies for B-Rep solids.

Traceability: [MANT1988] Ch. 6 boundary models, Ch. 10 half-edge
storage invariants, and Ch. 13.1 face-equation geometric validity.
C++ counterpart of Java's `PolyhedralBoundedSolidValidationEngineTest`.
*/
typedef PolyhedralBoundedSolidValidationEngine Engine;

static SolidPtr createUnitBox()
{
    return SolidPtr(PolyhedralBoundedSolidTestFixtures::createBoxSolid(
        1.0, 1.0, 1.0, 0.0, 0.0, 0.0));
}

TEST(PolyhedralBoundedSolidValidationEngineTest, given_mantFixture_when_validateIntermediate_then_returnsTrueAndMarksSolidValid)
{
    // 1. Arrange
    SolidPtr solid(PolyhedralBoundedSolidTestFixtures::createMant1986_1Solid());

    // Action
    bool result = Engine::validateIntermediate(solid.get(), false);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_TRUE(solid->isValid());
}

TEST(PolyhedralBoundedSolidValidationEngineTest, given_validBoxSolid_when_validateStrict_then_returnsTrueAndMarksSolidValid)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();

    // Action
    bool result = Engine::validateStrict(solid.get());

    // Assert
    EXPECT_TRUE(result);
    EXPECT_TRUE(solid->isValid());
}

TEST(PolyhedralBoundedSolidValidationEngineTest, given_loopWithoutStartHalfEdge_when_validateStrict_then_returnsFalseAndMarksSolidInvalid)
{
    // 1. Arrange
    SolidPtr solid = createUnitBox();
    solid->getPolygonsList().get(0)->getBoundariesList().get(0)
        ->setBoundaryStartHalfEdge(nullptr);

    // Action
    bool result = Engine::validateStrict(solid.get());

    // Assert
    EXPECT_FALSE(result);
    EXPECT_FALSE(solid->isValid());
}

TEST(PolyhedralBoundedSolidValidationEngineTest, given_twoEdgeWireLoop_when_validateStrict_then_rejectsMalformedLoop)
{
    // 1. Arrange
    // The constructor of the loop adds it to its face, which releases it
    SolidPtr solid = createUnitBox();
    _PolyhedralBoundedSolidLoop* malformed =
        new _PolyhedralBoundedSolidLoop(solid->getPolygonsList().get(0));
    _PolyhedralBoundedSolidHalfEdge* first = new _PolyhedralBoundedSolidHalfEdge(
        solid->getVerticesList().get(0), malformed);
    _PolyhedralBoundedSolidHalfEdge* second = new _PolyhedralBoundedSolidHalfEdge(
        solid->getVerticesList().get(1), malformed);
    malformed->getHalfEdgesList().add(first);
    malformed->getHalfEdgesList().add(second);
    malformed->setBoundaryStartHalfEdge(first);
    java::String message;

    // Action
    bool result = _GeometricStrictLoopsStrategy().validate(solid.get(),
        PolyhedralBoundedSolidNumericPolicy::forSolid(solid.get()), &message);

    // Assert
    EXPECT_FALSE(result);
    EXPECT_TRUE(message.contains("loop with fewer than 3 edges"))
        << message.c_str();
}
