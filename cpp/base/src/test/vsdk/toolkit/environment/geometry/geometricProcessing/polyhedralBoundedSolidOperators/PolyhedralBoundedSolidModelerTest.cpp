#include <memory>
#include <gtest/gtest.h>
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/curve/ParametricCurve.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidVertex.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.h"

// Sweeps, solids made from curves and the entry points of the operations.
// C++ port of Java's PolyhedralBoundedSolidModelerTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
// Traceability: [MANT1988] Ch. 12 (sweeps), Ch. 14 (splitting), Ch. 15 (set
// operations).

// Sweeps the wire (0, start), (1, middle), (4, end) around the X axis and
// compares the solid with its frustums.
static void
checkSweptWire(double start, double middle, double end, int vertices)
{
    // 1. Arrange
    const int sides = 12;
    PolyhedralBoundedSolid solid;
    PolyhedralBoundedSolidEulerOperators::mvfs(&solid, Vector3Dd(0, start, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(&solid, 1, 1, 2, Vector3Dd(1, middle, 0));
    PolyhedralBoundedSolidEulerOperators::smev(&solid, 1, 2, 3, Vector3Dd(4, end, 0));
    const double unitArea = sides / 2.0 * java::Math::sin(2 * java::Math::PI / sides);
    const double expected = unitArea / 3 * (
        (start * start + start * middle + middle * middle) +
        3 * (middle * middle + middle * end + end * end));

    // Action
    PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(&solid, sides);

    // Assert
    EXPECT_EQ(vertices, solid.getVerticesList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(&solid));
    EXPECT_NEAR(expected, java::Math::abs(
        PolyhedralBoundedSolidVolumeOracle::solidVolume(&solid)), 1e-9);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireAwayFromTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(1, 2, 1, 36);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithItsStartOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(0, 2, 1, 25);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithItsEndOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(1, 2, 0, 25);
}

TEST(PolyhedralBoundedSolidModelerTest, given_aWireWithBothEndsOnTheAxis_when_swept_then_isTheSolidOfItsFrustums)
{
    // 1. Arrange / Action / Assert
    checkSweptWire(0, 2, 0, 14);
}

typedef std::unique_ptr<PolyhedralBoundedSolid> SolidPtr;

static void
addContour(ParametricCurve& curve, const double (&points)[4][2])
{
    for ( int i = 0; i <= 4; i++ ) {
        java::ArrayList<Vector3Dd> corner;
        corner.add(Vector3Dd(points[i % 4][0], points[i % 4][1], 0));
        curve.addPoint(corner, ParametricCurve::CORNER);
    }
}

static PolyhedralBoundedSolid*
box(double x)
{
    return PolyhedralBoundedSolidTestFixtures::createBoxSolid(1, 1, 1, x, 0, 0);
}

static double
volumeOf(const SolidPtr& solid)
{
    return PolyhedralBoundedSolidVolumeOracle::solidVolume(solid.get());
}

TEST(PolyhedralBoundedSolidModelerTest, given_aContourWithAHole_when_extruded_then_theSolidHasTheVolumeOfTheFrame)
{
    // 1. Arrange
    ParametricCurve curve;
    addContour(curve, {{0, 0}, {4, 0}, {4, 4}, {0, 4}});
    curve.addPoint(java::ArrayList<Vector3Dd>(), ParametricCurve::BREAK);
    addContour(curve, {{1, 1}, {1, 3}, {3, 3}, {3, 1}});

    // Action
    SolidPtr solid(PolyhedralBoundedSolidModeler::createBrepFromParametricCurve(&curve));
    ASSERT_NE(nullptr, solid);
    long loops = solid->getPolygonsList().get(0)->getBoundariesList().size();
    PolyhedralBoundedSolidEulerConstructions::translationalSweepExtrudeFacePlanar(
        solid.get(), solid->getPolygonsList().get(0),
        Matrix4x4d().translation(0, 0, 2));

    // Assert
    EXPECT_EQ(2, loops);
    EXPECT_EQ(16, solid->getVerticesList().size());
    EXPECT_EQ(10, solid->getPolygonsList().size());
    EXPECT_TRUE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid.get()));
    EXPECT_NEAR((16 - 4) * 2, java::Math::abs(volumeOf(solid)), 1e-9);
}

TEST(PolyhedralBoundedSolidModelerTest, given_anInvalidSweep_when_asked_then_theWireDoesNotChange)
{
    // 1. Arrange
    PolyhedralBoundedSolid wire;
    PolyhedralBoundedSolidEulerOperators::mvfs(&wire, Vector3Dd(0, 1, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(&wire, 1, 1, 2, Vector3Dd(1, 1, 0));

    // Action
    PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(&wire, 2);
    PolyhedralBoundedSolidModeler::rotationalSweepExtrudeWireAroundXAxis(nullptr, 8);

    // Assert
    EXPECT_EQ(2, wire.getVerticesList().size());
    EXPECT_EQ(1, wire.getPolygonsList().size());
}

TEST(PolyhedralBoundedSolidModelerTest, given_aBox_when_split_then_thePartsHaveTheVolumeOfEachSide)
{
    // 1. Arrange
    java::ArrayList<PolyhedralBoundedSolid*> above;
    java::ArrayList<PolyhedralBoundedSolid*> below;
    SolidPtr solid(box(0));
    double lowest = java::Double::POSITIVE_INFINITY;
    for ( int i = 0; i < solid->getVerticesList().size(); i++ ) {
        lowest = java::Math::min(lowest, solid->getVerticesList().get(i)->getPosition().z());
    }
    InfinitePlane plane(Vector3Dd(0, 0, 1), Vector3Dd(0, 0, lowest + 0.25));

    // Action
    PolyhedralBoundedSolidModeler::split(solid.get(), plane, above, below);

    // Assert
    ASSERT_EQ(1, above.size());
    ASSERT_EQ(1, below.size());
    SolidPtr upperPart(above.get(0));
    SolidPtr lowerPart(below.get(0));
    EXPECT_NEAR(0.75, volumeOf(upperPart), 1e-9);
    EXPECT_NEAR(0.25, volumeOf(lowerPart), 1e-9);
}

TEST(PolyhedralBoundedSolidModelerTest, given_twoBoxes_when_operatedInPlace_then_theResultIsTheOneOfTheCopies)
{
    const double expectedVolumes[] = { 1.5, 0.5, 0.5 };
    for ( int operation = 1; operation <= 3; operation++ ) {
        SCOPED_TRACE(operation);

        // 1. Arrange
        SolidPtr a(box(0));
        SolidPtr b(box(0.5));
        SolidPtr consumedA(box(0));
        SolidPtr consumedB(box(0.5));

        // Action
        SolidPtr result(PolyhedralBoundedSolidModeler::setOpDestructive(
            consumedA.get(), consumedB.get(), operation, false, true, true));
        SolidPtr ofCopies(PolyhedralBoundedSolidModeler::setOp(a.get(), b.get(), operation));

        // Assert
        EXPECT_NEAR(expectedVolumes[operation - 1], volumeOf(result), 1e-9);
        EXPECT_STREQ(ofCopies->toString().c_str(), result->toString().c_str());
    }
}

// C++ only: Java throws a NullPointerException
TEST(PolyhedralBoundedSolidModelerTest, given_noSolid_when_transformed_then_nothingHappens)
{
    EXPECT_NO_THROW(PolyhedralBoundedSolidModeler::applyTransformation(nullptr, Matrix4x4d().translation(1, 2, 3)));
}

TEST(PolyhedralBoundedSolidModelerTest, given_aContourOfTwoPoints_when_converted_then_theSolidHasOnlyThem)
{
    // 1. Arrange
    ParametricCurve curve;
    addContour(curve, {{0, 0}, {4, 0}});

    // Action
    SolidPtr solid(PolyhedralBoundedSolidModeler::createBrepFromParametricCurve(&curve));

    // Assert
    ASSERT_NE(nullptr, solid);
    EXPECT_EQ(2, solid->getVerticesList().size());
    EXPECT_FALSE(PolyhedralBoundedSolidValidationEngine::validateStrict(solid.get()));
}
