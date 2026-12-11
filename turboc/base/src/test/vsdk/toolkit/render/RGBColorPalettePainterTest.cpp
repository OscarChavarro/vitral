#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/render/RGBColorPalettePainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `RGBColorPalettePainterTest`: the HUD bar of a
palette of 4 colors over a viewport of 1000 x 500 pixels; the bar is 400
pixels high from y = 50, 24 pixels wide from x = 928, and each band is 100
pixels high.
*/
static const double EPS = 1.0e-9;
static const int WIDTH = 1000;
static const int HEIGHT = 500;

static void initPalette(RGBColorPalette& palette)
{
    palette.init(4);
    palette.setColorAt(2, 1.0, 0.0, 0.0);
}

TEST(RGBColorPalettePainterTest, given_paletteWithoutSelection_when_painted_then_bandsFrameAndName)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", -1, WIDTH, HEIGHT);

    // Assert
    ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 4 + 4 + 1);
    const Gizmo2DDrawList::Primitive& band = primitives.get(2);
    EXPECT_TRUE(band.getKind() == Gizmo2DDrawList::Kind::POLYGON);
    EXPECT_NEAR(band.getX(0), 928, EPS);
    EXPECT_NEAR(band.getY(0), 250, EPS);
    EXPECT_NEAR(band.getY(2), 350, EPS);
    EXPECT_EQ(band.getColor().distance(ColorRgb(1, 0, 0)), 0.0);
    const Gizmo2DDrawList::Primitive& frameTop = primitives.get(4);
    EXPECT_TRUE(frameTop.getKind() == Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(frameTop.getX(0), 926, EPS);
    EXPECT_NEAR(frameTop.getY(0), 48, EPS);
    const Gizmo2DDrawList::Primitive& name = primitives.get(8);
    EXPECT_TRUE(name.getKind() == Gizmo2DDrawList::Kind::LABEL);
    EXPECT_STREQ(name.getText().c_str(), "palette[0]");
    EXPECT_NEAR(name.getX(0), 940, EPS);
    EXPECT_NEAR(name.getY(0), 25, EPS);
}

TEST(RGBColorPalettePainterTest, given_selectedColor_when_painted_then_twoTrianglesPointToItsBand)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[3]", 2, WIDTH, HEIGHT);

    // Assert
    ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 2 + 4 + 4 + 1);
    const Gizmo2DDrawList::Primitive& before = primitives.get(0);
    EXPECT_FALSE(before.isOverlay());
    EXPECT_NEAR(before.getX(1), 922, EPS);
    EXPECT_NEAR(before.getY(1), 300, EPS);
    const Gizmo2DDrawList::Primitive& after = primitives.get(1);
    EXPECT_NEAR(after.getX(1), 958, EPS);
    EXPECT_NEAR(after.getY(1), 300, EPS);
}

TEST(RGBColorPalettePainterTest, given_colorOutOfThePalette_when_painted_then_noTriangles)
{
    // 1. Arrange
    RGBColorPalette palette;
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", 4, WIDTH, HEIGHT);

    // Assert
    EXPECT_EQ(list.getPrimitivesInDrawingOrder().size(), 4 + 4 + 1);
}

TEST(RGBColorPalettePainterTest, given_emptyPalette_when_painted_then_nothing)
{
    // 1. Arrange
    RGBColorPalette palette;
    palette.init(0);
    Gizmo2DDrawList list;

    // Action
    RGBColorPalettePainter::paint(&list, &palette, "palette[0]", 0, WIDTH, HEIGHT);

    // Assert
    EXPECT_TRUE(list.isEmpty());
}

VITRAL_TEST_MAIN()
