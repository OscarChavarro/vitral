#include <gtest/gtest.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/render/doom/DoomMapThingPainter.h"
#include "vsdk/toolkit/render/doom/DoomMapThingShape.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

/*
C++ counterpart of Java's `DoomMapThingPainterTest`: the blocks of the things
for a size of 192 map units: the arrow is the arrow of the player, 192 long,
48 wide at its shaft, 128 at its head and 32 high.
*/
namespace {

const double EPS = 1.0e-9;
const double SIZE = 192.0;

double signedArea(const java::ArrayList<Vector3Dd>& outline)
{
    double area = 0.0;
    for ( long i = 0; i < outline.size(); i++ ) {
        const Vector3Dd& a = outline.get(i);
        const Vector3Dd& b = outline.get((i + 1) % outline.size());
        area += a.x() * b.y() - b.x() * a.y();
    }
    return area / 2.0;
}

}

namespace {

/** The name of a color from its hue, of one with little saturation from its lightness */
const char* nameOf(const ColorRgb& c)
{
    const double r = c.getR();
    const double g = c.getG();
    const double b = c.getB();
    const double high = java::Math::max(r, java::Math::max(g, b));
    const double range = high - java::Math::min(r, java::Math::min(g, b));
    if ( high < 0.4 ) {
        return "dark";
    }
    if ( range < 0.1 ) {
        return high > 0.95 ? "white" : "gray";
    }
    const double sixth = high == r ? (g - b) / range : (high == g ? 2.0 + (b - r) / range : 4.0 + (r - g) / range);
    const double hue = 60.0 * (sixth < 0.0 ? sixth + 6.0 : sixth);
    if ( hue < 15.0 || hue > 345.0 ) {
        return "red";
    }
    if ( hue < 45.0 ) {
        return high < 0.7 ? "brown" : "orange";
    }
    return hue < 75.0 ? "yellow" : (hue < 160.0 ? "green" : (hue < 200.0 ? "cyan" : (hue < 270.0 ? "blue" :
        "magenta")));
}

void expectLook(DoomMapThingCategory category, DoomMapThingShape shape, const char* color)
{
    EXPECT_EQ(shape, DoomMapThingPainter::getShape(category)) << DoomMapThingCategoryUtil::name(category);
    EXPECT_STREQ(color, nameOf(DoomMapThingPainter::getColor(category))) << DoomMapThingCategoryUtil::name(category);
}

}

TEST(DoomMapThingPainterTest, given_arrow_when_outlined_then_sevenCornersPointingToX)
{
    // Arrange
    DoomMapThingShape shape = DoomMapThingShape::ARROW;

    // Action
    java::ArrayList<Vector3Dd> outline = DoomMapThingPainter::createOutline(shape, SIZE);

    // Assert
    ASSERT_EQ(7, outline.size());
    EXPECT_NEAR(-96.0, outline.get(0).x(), EPS);
    EXPECT_NEAR(-24.0, outline.get(0).y(), EPS);
    EXPECT_NEAR(16.0, outline.get(1).x(), EPS);
    EXPECT_NEAR(-64.0, outline.get(2).y(), EPS);
    EXPECT_NEAR(96.0, outline.get(3).x(), EPS);
    EXPECT_NEAR(0.0, outline.get(3).y(), EPS);
}

TEST(DoomMapThingPainterTest, given_eachShape_when_outlined_then_counterclockwiseAndOfItsCorners)
{
    // Arrange
    const DoomMapThingShape* shapes = DoomMapThingShapeUtil::values();
    const int corners[] = {7, 12, 12, 4, 4, 8, 3};

    for ( int i = 0; i < DoomMapThingShapeUtil::COUNT; i++ ) {
        // Action
        java::ArrayList<Vector3Dd> outline = DoomMapThingPainter::createOutline(shapes[i], SIZE);

        // Assert
        EXPECT_EQ(corners[i], outline.size()) << "shape " << i;
        EXPECT_GT(signedArea(outline), 0.0) << "shape " << i;
    }
}

TEST(DoomMapThingPainterTest, given_eachShape_when_built_then_aValidPrism)
{
    // Arrange
    DoomMapThingPainter painter(SIZE);
    const DoomMapThingShape* shapes = DoomMapThingShapeUtil::values();

    for ( int i = 0; i < DoomMapThingShapeUtil::COUNT; i++ ) {
        // Action
        PolyhedralBoundedSolid* solid = painter.getSolid(shapes[i]);

        // Assert
        ASSERT_NE(nullptr, solid);
        const long corners = DoomMapThingPainter::createOutline(shapes[i], SIZE).size();
        EXPECT_EQ(2 * corners, solid->getVerticesList().size()) << "shape " << i;
        EXPECT_EQ(corners + 2, solid->getPolygonsList().size()) << "shape " << i;
        double* minMax = solid->getMinMax();
        EXPECT_NEAR(0.0, minMax[2], EPS) << "shape " << i;
        EXPECT_NEAR(32.0, minMax[5], EPS) << "shape " << i;
        delete[] minMax;
        EXPECT_EQ(solid, painter.getSolid(shapes[i])) << "shape " << i;
    }
}

TEST(DoomMapThingPainterTest, given_categories_when_shaped_then_arrowsForPlayersAndMonstersAndAStarForTeleports)
{
    // Arrange
    DoomMapThingPainter painter(SIZE);

    // Action
    PolyhedralBoundedSolid* player = painter.getSolid(DoomMapThingCategory::PLAYER_START);
    PolyhedralBoundedSolid* monster = painter.getSolid(DoomMapThingCategory::MONSTER);

    // Assert
    EXPECT_EQ(player, monster);
    EXPECT_EQ(DoomMapThingShape::STAR, DoomMapThingPainter::getShape(DoomMapThingCategory::TELEPORT_DESTINATION));
    EXPECT_NEAR(0.0, DoomMapThingPainter::getColor(DoomMapThingCategory::PLAYER_START).getB(), EPS);
    EXPECT_GT(DoomMapThingPainter::getColor(DoomMapThingCategory::MONSTER).getR(), 0.8);
    EXPECT_NEAR(0.3825, DoomMapThingPainter::getMaterial(DoomMapThingCategory::PLAYER_START).getAmbient().getG(),
        EPS);
}

TEST(DoomMapThingPainterTest, given_thingFacingNorth_when_placed_then_itsTipPointsToY)
{
    // Arrange
    Matrix4x4d model = DoomMapThingPainter::getModelMatrix(100.0, 200.0, 8.0, java::Math::PI / 2.0);

    // Action
    Vector3Dd tip = model.multiply(Vector3Dd(96.0, 0.0, 0.0));

    // Assert
    EXPECT_NEAR(100.0, tip.x(), 1.0e-6);
    EXPECT_NEAR(296.0, tip.y(), 1.0e-6);
    EXPECT_NEAR(10.0, tip.z(), 1.0e-6);
}

TEST(DoomMapThingPainterTest, given_eachCategory_when_drawn_then_itsShapeAndColorAreTheDocumentedOnes)
{
    // Assert: the table of the documentation of DoomMapThingPainter
    expectLook(DoomMapThingCategory::PLAYER_START, DoomMapThingShape::ARROW, "yellow");
    expectLook(DoomMapThingCategory::DEATHMATCH_START, DoomMapThingShape::ARROW, "orange");
    expectLook(DoomMapThingCategory::MONSTER, DoomMapThingShape::ARROW, "red");
    expectLook(DoomMapThingCategory::TELEPORT_DESTINATION, DoomMapThingShape::STAR, "cyan");
    expectLook(DoomMapThingCategory::HEALTH, DoomMapThingShape::CROSS, "green");
    expectLook(DoomMapThingCategory::POWER_UP, DoomMapThingShape::CROSS, "magenta");
    expectLook(DoomMapThingCategory::ARMOR, DoomMapThingShape::DIAMOND, "blue");
    expectLook(DoomMapThingCategory::KEY, DoomMapThingShape::DIAMOND, "white");
    expectLook(DoomMapThingCategory::WEAPON, DoomMapThingShape::SQUARE, "gray");
    expectLook(DoomMapThingCategory::AMMUNITION, DoomMapThingShape::SQUARE, "brown");
    expectLook(DoomMapThingCategory::OBSTACLE, DoomMapThingShape::OCTAGON, "gray");
    expectLook(DoomMapThingCategory::DECORATION, DoomMapThingShape::OCTAGON, "dark");
    expectLook(DoomMapThingCategory::GAME_CONTROL, DoomMapThingShape::TRIANGLE, "blue");
    expectLook(DoomMapThingCategory::UNKNOWN, DoomMapThingShape::TRIANGLE, "gray");
}

TEST(DoomMapThingPainterTest, given_painter_when_asked_then_flatSurfacesWithTheLightOverTheSouthwest)
{
    // Arrange
    DoomMapThingPainter painter(SIZE);

    // Action
    const RendererConfiguration& quality = painter.getQuality();
    const Vector3Dd light = DoomMapThingPainter::getLightPosition(10.0, 20.0, 30.0);

    // Assert
    EXPECT_NEAR(SIZE, painter.getSize(), EPS);
    EXPECT_NEAR(32.0, painter.getThickness(), EPS);
    EXPECT_EQ(+RendererConfiguration::SHADING_TYPE_FLAT, quality.getShadingType());
    EXPECT_TRUE(quality.isSurfacesSet());
    EXPECT_FALSE(quality.isWiresSet());
    EXPECT_FALSE(quality.isTextureSet());
    EXPECT_NEAR(10.0 - 100.0, light.x(), EPS);
    EXPECT_NEAR(20.0 - 200.0, light.y(), EPS);
    EXPECT_NEAR(30.0 + 400.0, light.z(), EPS);
}
