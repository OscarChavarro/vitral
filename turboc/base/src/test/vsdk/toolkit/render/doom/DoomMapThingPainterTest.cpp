#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"

/*
C++ counterpart of Java's `DoomMapThingPainterTest`: the blocks of the things
for a size of 192 map units: the arrow is the arrow of the player, 192 long,
48 wide at its shaft, 128 at its head and 32 high.
*/
static const double EPS = 1.0e-9;
static const double SIZE = 192.0;

static double signedArea(const ArrayList<Vector3Dd>& outline)
{
    double area = 0.0;
    long i;

    for ( i = 0; i < outline.size(); i++ ) {
        const Vector3Dd& a = outline.get(i);
        const Vector3Dd& b = outline.get((i + 1) % outline.size());
        area += a.x() * b.y() - b.x() * a.y();
    }
    return area / 2.0;
}

TEST(DoomMapThingPainterTest, given_arrow_when_outlined_then_sevenCornersPointingToX)
{
    // Arrange
    const DoomMapThingShape shape = DoomMapThingShape::ARROW;

    // Action
    const ArrayList<Vector3Dd> outline = DoomMapThingPainter::createOutline(shape, SIZE);

    // Assert
    ASSERT_EQ(outline.size(), 7);
    EXPECT_NEAR(outline.get(0).x(), -96.0, EPS);
    EXPECT_NEAR(outline.get(0).y(), -24.0, EPS);
    EXPECT_NEAR(outline.get(1).x(), 16.0, EPS);
    EXPECT_NEAR(outline.get(2).y(), -64.0, EPS);
    EXPECT_NEAR(outline.get(3).x(), 96.0, EPS);
    EXPECT_NEAR(outline.get(3).y(), 0.0, EPS);
}

TEST(DoomMapThingPainterTest, given_eachShape_when_outlined_then_counterclockwiseAndOfItsCorners)
{
    // Arrange
    const long corners[DoomMapThingShape::COUNT] = {7, 12, 12, 4, 4, 8, 3};
    long i;

    for ( i = 0; i < DoomMapThingShape::COUNT; i++ ) {
        // Action
        const ArrayList<Vector3Dd> outline =
            DoomMapThingPainter::createOutline(DoomMapThingShape((DoomMapThingShape::Value)i), SIZE);

        // Assert
        EXPECT_EQ(outline.size(), corners[i]);
        EXPECT_GT(signedArea(outline), 0.0);
    }
}

TEST(DoomMapThingPainterTest, given_eachShape_when_built_then_aValidPrism)
{
    // Arrange
    DoomMapThingPainter painter(SIZE);
    long i;

    for ( i = 0; i < DoomMapThingShape::COUNT; i++ ) {
        const DoomMapThingShape shape((DoomMapThingShape::Value)i);

        // Action
        PolyhedralBoundedSolid* solid = painter.getSolid(shape);

        // Assert
        const long corners = DoomMapThingPainter::createOutline(shape, SIZE).size();
        EXPECT_EQ(solid->getVerticesList().size(), 2 * corners);
        EXPECT_EQ(solid->getPolygonsList().size(), corners + 2);
        double* minMax = solid->getMinMax();
        EXPECT_NEAR(minMax[2], 0.0, EPS);
        EXPECT_NEAR(minMax[5], 32.0, EPS);
        delete[] minMax;
        EXPECT_TRUE(painter.getSolid(shape) == solid);
    }
}

TEST(DoomMapThingPainterTest, given_categories_when_shaped_then_arrowsForPlayersAndMonstersAndAStarForTeleports)
{
    // Arrange
    DoomMapThingPainter painter(SIZE);

    // Action
    PolyhedralBoundedSolid* player = painter.getSolid(DoomMapThingCategory(DoomMapThingCategory::PLAYER_START));
    PolyhedralBoundedSolid* monster = painter.getSolid(DoomMapThingCategory(DoomMapThingCategory::MONSTER));

    // Assert
    EXPECT_TRUE(monster == player);
    EXPECT_TRUE(DoomMapThingPainter::getShape(DoomMapThingCategory::TELEPORT_DESTINATION) ==
                DoomMapThingShape::STAR);
    EXPECT_NEAR(DoomMapThingPainter::getColor(DoomMapThingCategory::PLAYER_START).getB(), 0.0, EPS);
    EXPECT_GT(DoomMapThingPainter::getColor(DoomMapThingCategory::MONSTER).getR(), 0.8);
    EXPECT_NEAR(DoomMapThingPainter::getMaterial(DoomMapThingCategory::PLAYER_START).getAmbient().getG(),
                0.3825, EPS);
}

TEST(DoomMapThingPainterTest, given_thingFacingNorth_when_placed_then_itsTipPointsToY)
{
    // Arrange
    const Matrix4x4d model = DoomMapThingPainter::getModelMatrix(100.0, 200.0, 8.0, acos(-1.0) / 2.0);

    // Action
    const Vector3Dd tip = model.multiply(Vector3Dd(96.0, 0.0, 0.0));

    // Assert
    EXPECT_NEAR(tip.x(), 100.0, 1.0e-6);
    EXPECT_NEAR(tip.y(), 296.0, 1.0e-6);
    EXPECT_NEAR(tip.z(), 10.0, 1.0e-6);
}

VITRAL_TEST_MAIN()
