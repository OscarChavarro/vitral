// C++ port of Java's LaminaPolicyTest
// (environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators).
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.h"

typedef PolyhedralBoundedSolidVolumeOracle Oracle;
typedef PolyhedralBoundedSolidVolumeOracle::OrientedBox OrientedBox;
typedef PolyhedralBoundedSolidModeler Modeler;
typedef PolyhedralBoundedSolidValidationEngine Validation;

/**
A right triangle lamina with legs `length` and `height` (area
length height / 2) in the plane z = 0. With length 1 the model scale is
about 1.
*/
static PolyhedralBoundedSolid*
triangleLamina(double length, double height)
{
    PolyhedralBoundedSolid* solid = new PolyhedralBoundedSolid();

    PolyhedralBoundedSolidEulerOperators::mvfs(solid,
        Vector3Dd(0, 0, 0), 1, 1);
    PolyhedralBoundedSolidEulerOperators::smev(solid, 1, 1, 2,
        Vector3Dd(length, 0, 0));
    PolyhedralBoundedSolidEulerOperators::smev(solid, 1, 2, 3,
        Vector3Dd(0, height, 0));
    PolyhedralBoundedSolidEulerOperators::smef(solid, 1, 3, 1, 2);
    return solid;
}

TEST(LaminaPolicyTest, given_blocksSharingPartOfAFace_when_intersecting_then_validLamina)
{
    // 1. Arrange
    PolyhedralBoundedSolid* a = OrientedBox(2, 2, 1,
        Oracle::translation(0, 0, 0)).toSolid();
    PolyhedralBoundedSolid* b = OrientedBox(1, 1, 1,
        Oracle::translation(0.5, 0.5, 1.0)).toSolid();

    String message;

    // Action
    PolyhedralBoundedSolid* result = Modeler::setOp(a, b,
        Modeler::INTERSECTION);
    PolyhedralBoundedSolidTopologySummary summary =
        PolyhedralBoundedSolidTopologySummary::from(result);

    const double volume = Oracle::solidVolume(result);
    const BOOLEAN valid = Validation::validateStrict(result, &message);

    // Assert
    EXPECT_FALSE(Modeler::isEmptyResult(result));
    EXPECT_EQ(2, result->getPolygonsList().size());
    EXPECT_EQ(1, summary.getShellCount());
    EXPECT_NEAR(0.0, volume, 1.0e-12);
    EXPECT_TRUE(valid);
    delete a;
    delete b;
    delete result;
}

/**
A shared part that is not the intersection of two convex faces gives no
lamina: the regularised answer, the empty solid, is returned.
*/
TEST(LaminaPolicyTest, given_solidsSharingANonConvexPart_when_intersecting_then_emptyAndTheOthersKeepTheVolume)
{
    // 1. Arrange
    Matrix4x4d identity;
    PolyhedralBoundedSolid* below =
        CellSolid::ofBox(0, 0, 0, 4, 4, 1).toSolid(identity);
    PolyhedralBoundedSolid* above = CellSolid::ofBox(1, 1, 1, 3, 2, 2)
        .withBox(1, 2, 1, 2, 3, 2).toSolid(identity);

    // Action
    PolyhedralBoundedSolid* common = Modeler::setOp(below, above,
        Modeler::INTERSECTION);
    PolyhedralBoundedSolid* joined = Modeler::setOp(below, above,
        Modeler::UNION);

    // Assert
    EXPECT_TRUE(Modeler::isEmptyResult(common));
    EXPECT_NEAR(19.0, Oracle::solidVolume(joined), 1.0e-12);
    delete joined;
    delete common;
    delete above;
    delete below;
}

TEST(LaminaPolicyTest, given_laminaWithRealArea_when_validatedStrictly_then_valid)
{
    // 1. Arrange
    PolyhedralBoundedSolid* lamina = triangleLamina(1.0, 1.0e-2);
    String message;

    // Action
    const BOOLEAN valid = Validation::validateStrict(lamina, &message);

    // Assert
    EXPECT_TRUE(valid);
    delete lamina;
}

TEST(LaminaPolicyTest, given_collapsedLamina_when_validatedStrictly_then_rejected)
{
    // 1. Arrange
    PolyhedralBoundedSolid* lamina = triangleLamina(1.0, 1.0e-7);
    String report;

    // Action
    const BOOLEAN valid = Validation::validateStrict(lamina, &report);

    // Assert
    EXPECT_FALSE(valid);
    // A sliver this thin has no measurable plane either; either report
    // rejects it.
    EXPECT_TRUE(report.indexOf(String("is collapsed")) >= 0 ||
        report.indexOf(String("was not able to compute containing plane")) >=
            0);
    delete lamina;
}

VITRAL_TEST_MAIN()
