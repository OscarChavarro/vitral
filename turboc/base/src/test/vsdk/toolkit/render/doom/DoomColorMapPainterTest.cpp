#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomColorMap.h"
#include "vsdk/toolkit/render/doom/DoomColorMapPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomColorMapPainterTest`: the HUD of a light map
over a viewport of 1000 x 500 pixels, for a palette of 4 colors: both bars are
400 pixels high from y = 50 and 24 pixels wide, A from x = 856 and B from
x = 928, and each band is 100 pixels high.
*/
static const double EPS = 1.0e-9;
static const int WIDTH = 1000;
static const int HEIGHT = 500;

static void initPalette(RGBColorPalette& palette)
{
    palette.init(4);
    palette.setColorAt(0, 1, 0, 0);
    palette.setColorAt(1, 0, 1, 0);
    palette.setColorAt(2, 0, 0, 1);
    palette.setColorAt(3, 1, 1, 1);
}

/// A map that darkens every color to the next one, and the last to the first
static DoomColorMap createMap()
{
    ArrayList<unsigned char> indexes;
    indexes.add(1);
    indexes.add(2);
    indexes.add(3);
    indexes.add(0);
    return DoomColorMap(indexes);
}

/// Whether a color that getColorAt gave is the one given; the color is deleted
static BOOLEAN isColor(ColorRgb* color, double r, double g, double b)
{
    const BOOLEAN same = color != NULL && color->distance(ColorRgb(r, g, b)) == 0.0;
    delete color;
    return same;
}

TEST(DoomColorMapPainterTest, given_paletteAndMap_when_remapped_then_eachColorTakesTheColorOfItsIndex)
{
    // 1. Arrange
    RGBColorPalette palette;
    initPalette(palette);

    // Action
    RGBColorPalette remapped;
    createMap().remap(palette, &remapped);

    // Assert
    EXPECT_EQ(remapped.size(), 4);
    EXPECT_TRUE(isColor(remapped.getColorAt(0), 0, 1, 0));
    EXPECT_TRUE(isColor(remapped.getColorAt(1), 0, 0, 1));
    EXPECT_TRUE(isColor(remapped.getColorAt(2), 1, 1, 1));
    EXPECT_TRUE(isColor(remapped.getColorAt(3), 1, 0, 0));
    EXPECT_TRUE(isColor(palette.getColorAt(0), 1, 0, 0));
}

TEST(DoomColorMapPainterTest, given_paletteAndMap_when_painted_then_barsAOfThePaletteAndBOfTheMap)
{
    // 1. Arrange
    RGBColorPalette palette;
    const DoomColorMap map = createMap();
    Gizmo2DDrawList list;
    initPalette(palette);

    // Action
    DoomColorMapPainter::paint(&list, &palette, &map, WIDTH, HEIGHT);

    // Assert
    ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 2 * (4 + 4) + 2 + 7);
    const Gizmo2DDrawList::Primitive& firstOfA = primitives.get(0);
    EXPECT_NEAR(firstOfA.getX(0), 856, EPS);
    EXPECT_NEAR(firstOfA.getY(0), 50, EPS);
    EXPECT_EQ(firstOfA.getColor().distance(ColorRgb(1, 0, 0)), 0.0);
    const Gizmo2DDrawList::Primitive& firstOfB = primitives.get(8);
    EXPECT_NEAR(firstOfB.getX(0), 928, EPS);
    EXPECT_EQ(firstOfB.getColor().distance(ColorRgb(0, 1, 0)), 0.0);
    const Gizmo2DDrawList::Primitive& a = primitives.get(16);
    EXPECT_STREQ(a.getText().c_str(), "A");
    EXPECT_NEAR(a.getX(0), 868, EPS);
    EXPECT_NEAR(a.getY(0), 25, EPS);
    const Gizmo2DDrawList::Primitive& b = primitives.get(17);
    EXPECT_STREQ(b.getText().c_str(), "B");
    EXPECT_NEAR(b.getX(0), 940, EPS);
    const Gizmo2DDrawList::Primitive& arrowTail = primitives.get(18);
    EXPECT_TRUE(arrowTail.getKind() == Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(arrowTail.getX(0), 890, EPS);
    EXPECT_NEAR(arrowTail.getY(0), 22, EPS);
    const Gizmo2DDrawList::Primitive& arrowTip = primitives.get(21);
    EXPECT_NEAR(arrowTip.getX(0), 918, EPS);
    EXPECT_NEAR(arrowTip.getY(0), 25, EPS);
}

TEST(DoomColorMapPainterTest, given_emptyPalette_when_painted_then_nothing)
{
    // 1. Arrange
    RGBColorPalette palette;
    const DoomColorMap map = createMap();
    Gizmo2DDrawList list;
    palette.init(0);

    // Action
    DoomColorMapPainter::paint(&list, &palette, &map, WIDTH, HEIGHT);

    // Assert
    EXPECT_TRUE(list.isEmpty());
}

VITRAL_TEST_MAIN()
