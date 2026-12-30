#include <gtest/gtest.h>
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SolidPair.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

/*
Acceptance tests for the boolean-input preflight stage (Level 1 of the
stage-2 hardening plan, section 3.5): the solid construction pipeline (sphere,
cylinder, star, moon) produces geometrically and topologically valid solids
before the boolean pipeline starts.
C++ counterpart of Java's `PolyhedralBoundedSolidPreflightTest`.
*/
namespace {

typedef PolyhedralBoundedSolidNumericPolicy Policy;

SolidPtr createCylinder(double x, double z)
{
    SolidPtr solid(PolyhedralBoundedSolidEulerConstructions
        ::createCircularLamina(x, 0.0, 0.15, z, 30));
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid.get(), solid->findFace(1),
        Matrix4x4d().translation(0.0, 0.0, 0.5));
    return solid;
}

}

TEST(PolyhedralBoundedSolidPreflightTest, given_kurlanderBowlAndFirstStar_when_validateBooleanInputs_then_passes)
{
    // 1. Arrange
    SolidPair operands(CsgKurlanderBowlFixture::createBowlAndFirstStarOperands());
    java::String msg;

    // Action
    bool valid = PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(
        operands.first.get(), operands.second.get(), &msg);

    // Assert
    EXPECT_TRUE(valid) << msg.c_str();
}

TEST(PolyhedralBoundedSolidPreflightTest, given_moonAndShell_when_validateBooleanInputs_then_passes)
{
    // 1. Arrange
    SolidPair operands(CsgKurlanderBowlFixture::createShellAndFirstMoonOperands());
    java::String msg;

    // Action
    bool valid = PolyhedralBoundedSolidValidationEngine::validateBooleanInputs(
        operands.first.get(), operands.second.get(), &msg);

    // Assert
    EXPECT_TRUE(valid) << msg.c_str();
}

TEST(PolyhedralBoundedSolidPreflightTest, given_sphere16x8_when_inspectingFaces_then_allCoplanarWithinEpsilon)
{
    // 1. Arrange
    Sphere sphere(1.0);
    SolidPtr solid(sphere.exportToPolyhedralBoundedSolid());

    // Action
    bool valid = PolyhedralBoundedSolidValidationEngine::validateIntermediate(
        solid.get(), false);

    // Assert
    EXPECT_GT(solid->getPolygonsList().size(), 0);
    EXPECT_TRUE(valid);
}

TEST(PolyhedralBoundedSolidPreflightTest, given_twoCylindersWithSameRadius_when_inspectingEachSolid_then_noCoincidentVertices)
{
    // 1. Arrange
    SolidPtr cylA = createCylinder(0.0, 0.0);
    SolidPtr cylB = createCylinder(0.11, 0.06);
    java::String msgA;
    java::String msgB;

    // Action
    bool noCoincidentA = PolyhedralBoundedSolidGeometricValidator
        ::validateNoCoincidentVertices(cylA.get(),
            Policy::forSolid(cylA.get()), &msgA);
    bool noCoincidentB = PolyhedralBoundedSolidGeometricValidator
        ::validateNoCoincidentVertices(cylB.get(),
            Policy::forSolid(cylB.get()), &msgB);

    // Assert
    EXPECT_TRUE(noCoincidentA) << msgA.c_str();
    EXPECT_TRUE(noCoincidentB) << msgB.c_str();
}
