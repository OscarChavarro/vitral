#include <gtest/gtest.h>

#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"
#include <memory>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfacesTestRooms.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

/*
C++ counterpart of Java's `DoomLineSideElevationPainterTest`.
*/
namespace {

DoomLineSideElevationPart part(bool scrolling)
{
    return DoomLineSideElevationPart("WALL", 0.0, 64.0, 0.0, 32.0, 8.0, 72.0, 48.0, 16.0, scrolling,
                                     DoomMapDynamicState::MIDDLE);
}

}

namespace {

/** A font whose characters have all the same width */
class FixedMeasurer : public InputGizmo2DPainter::TextMeasurer {
private:
    int width;

public:
    explicit FixedMeasurer(int inWidth) : width(inWidth) {}
    int getTextWidth(const java::String& text, int) const override { return width * static_cast<int>(text.length()); }
    int getTextHeight(int fontSize) const override { return fontSize; }
};

const FixedMeasurer TEN_PIXELS(10);
const FixedMeasurer TWENTY_PIXELS(20);

void expectRectangle(const double r[4], double left, double top, double right, double bottom)
{
    EXPECT_DOUBLE_EQ(left, r[0]);
    EXPECT_DOUBLE_EQ(top, r[1]);
    EXPECT_DOUBLE_EQ(right, r[2]);
    EXPECT_DOUBLE_EQ(bottom, r[3]);
}

void expectBox(const Gizmo2DDrawList::Primitive& box, double left, double top, double right, double bottom,
               double gray)
{
    ASSERT_EQ(4, box.getNumberOfVertices());
    const double r[4] = {box.getX(0), box.getY(0), box.getX(2), box.getY(2)};
    expectRectangle(r, left, top, right, bottom);
    EXPECT_DOUBLE_EQ(gray, box.getColor().getR());
    EXPECT_DOUBLE_EQ(gray, box.getColor().getG());
    EXPECT_DOUBLE_EQ(gray, box.getColor().getB());
}

void expectLabel(const Gizmo2DDrawList::Primitive& label, const char* text, double x, double y)
{
    EXPECT_STREQ(text, label.getText().c_str());
    EXPECT_DOUBLE_EQ(x, label.getX(0));
    EXPECT_DOUBLE_EQ(y, label.getY(0));
}

}

/** With the rooms of DoomMapSurfacesTest */
class DoomLineSideElevationPainterRoomsTest : public ::testing::Test, protected DoomMapSurfacesTestRooms {
protected:
    const std::unique_ptr<DoomMapMedia> images;

    DoomLineSideElevationPainterRoomsTest() : images(media()) {}

    /** The side of the lower room: parts from 96 to 128 and from 0 to 16 */
    std::unique_ptr<DoomLineSideElevation> step() const
    {
        return std::unique_ptr<DoomLineSideElevation>(
            DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 0));
    }

    static DoomMap roomsWithoutTextures()
    {
        const DoomMap map = rooms(0, "-", 4, false);
        java::ArrayList<DoomLineSide> sides;
        for ( int i = 0; i < 2; i++ ) {
            sides.add(DoomLineSide(Vector2Di(0, 0), java::String("-"), java::String("-"), java::String("-"), i));
        }
        return DoomMap(java::String("TEST"), DoomSkyBackground(java::String("F_SKY1"), java::String("SKY1")),
                       map.getVertices(), map.getSectors(), sides, map.getLines(),
                       java::ArrayList<DoomBspLineSegment>(), java::ArrayList<DoomBspLeaf>(),
                       java::ArrayList<DoomBspNode>(), DoomLineBlockGrid(),
                       DoomSectorReachRejectionTable(2, java::ArrayList<unsigned char>()));
    }
};

TEST(DoomLineSideElevationPainterTest, TheRowsOfTheTextureGoUp)
{
    // Action
    double uv[4];
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(false), 64, 128, 40, uv);

    // Assert: a part that does not scroll ignores the tic
    EXPECT_DOUBLE_EQ(8.0 / 64.0, uv[0]);
    EXPECT_DOUBLE_EQ(1.0 - 16.0 / 128.0, uv[1]);
    EXPECT_DOUBLE_EQ(72.0 / 64.0, uv[2]);
    EXPECT_DOUBLE_EQ(1.0 - 48.0 / 128.0, uv[3]);
}

TEST(DoomLineSideElevationPainterTest, AScrollingPartIsOneColumnFurtherAtEachTic)
{
    // Action and assert: it starts again with the width of the texture
    double uv[4];
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(true), 64, 128, 10, uv);
    EXPECT_DOUBLE_EQ(18.0 / 64.0, uv[0]);
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(true), 64, 128, 74, uv);
    EXPECT_DOUBLE_EQ(18.0 / 64.0, uv[0]);
}

TEST_F(DoomLineSideElevationPainterRoomsTest, TheWallIsAtTheUpperRightCornerWithTheProportionsOfTheMap)
{
    // Arrange: 128 x 128 map units in 30 % of 800 pixels, 1.875 pixels each
    const std::unique_ptr<DoomLineSideElevation> elevation = step();

    // Action
    double upper[4];
    double lower[4];
    DoomLineSideElevationPainter::calculateRectangle(*elevation, elevation->getParts().get(0), 800, 600, upper);
    DoomLineSideElevationPainter::calculateRectangle(*elevation, elevation->getParts().get(1), 800, 600, lower);

    // Assert: the upper part from 96 to 128 and the lower one from 0 to 16
    expectRectangle(upper, 536.0, 56.0, 776.0, 116.0);
    expectRectangle(lower, 536.0, 266.0, 776.0, 296.0);
    // In a low viewport it is as high as its 60 %
    EXPECT_DOUBLE_EQ(120.0 / 128.0, DoomLineSideElevationPainter::getScale(*elevation, 2000, 200));
}

TEST_F(DoomLineSideElevationPainterRoomsTest, TheBackgroundIsBlackAndGrayWhereATextureIsMissing)
{
    // Arrange
    const std::unique_ptr<DoomLineSideElevation> elevation = step();
    const std::unique_ptr<DoomLineSideElevation> bare(
        DoomLineSideElevation::ofLineSide(roomsWithoutTextures(), *images, 0));
    Gizmo2DDrawList out;
    Gizmo2DDrawList bareOut;

    // Action
    DoomLineSideElevationPainter::paintBackground(&out, *elevation, 800, 600);
    DoomLineSideElevationPainter::paintBackground(&bareOut, *bare, 800, 600);

    // Assert
    ASSERT_EQ(1, out.getPrimitivesInDrawingOrder().size());
    expectBox(out.getPrimitivesInDrawingOrder().get(0), 536.0, 56.0, 776.0, 296.0, 0.0);
    ASSERT_EQ(3, bareOut.getPrimitivesInDrawingOrder().size());
    expectBox(bareOut.getPrimitivesInDrawingOrder().get(0), 536.0, 56.0, 776.0, 296.0, 0.0);
    expectBox(bareOut.getPrimitivesInDrawingOrder().get(1), 536.0, 56.0, 776.0, 116.0, 0.35);
    expectBox(bareOut.getPrimitivesInDrawingOrder().get(2), 536.0, 266.0, 776.0, 296.0, 0.35);
}

TEST_F(DoomLineSideElevationPainterRoomsTest, TheFrameHasItsNameAndTheNamesOfItsTextures)
{
    // Arrange
    const std::unique_ptr<DoomLineSideElevation> elevation = step();
    Gizmo2DDrawList out;
    Gizmo2DDrawList wide;

    // Action
    DoomLineSideElevationPainter::paintFrame(&out, *elevation, 800, 600, &TEN_PIXELS);
    DoomLineSideElevationPainter::paintFrame(&wide, *elevation, 800, 600, &TWENTY_PIXELS);

    // Assert: four sides, the name of 21 characters over their middle, and the names of two parts on black boxes
    const java::ArrayList<Gizmo2DDrawList::Primitive> p = out.getPrimitivesInDrawingOrder();
    ASSERT_EQ(9, p.size());
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(Gizmo2DDrawList::Kind::LINE, p.get(i).getKind());
        EXPECT_DOUBLE_EQ(3.0, p.get(i).getWidth());
        EXPECT_DOUBLE_EQ(p.get((i + 1) % 4).getX(0), p.get(i).getX(1));
        EXPECT_DOUBLE_EQ(p.get((i + 1) % 4).getY(0), p.get(i).getY(1));
    }
    expectLabel(p.get(4), "sideDef[0]  128 x 128", 656.0, 40.0);
    expectBox(p.get(5), 502.0, 73.0, 530.0, 99.0, 0.0);
    expectLabel(p.get(6), "UP", 516.0, 86.0);
    expectLabel(p.get(8), "LOW", 511.0, 281.0);
    // A name wider than the wall ends with it, to stay in the viewport
    expectLabel(wide.getPrimitivesInDrawingOrder().get(4), "sideDef[0]  128 x 128", 776.0 - 210.0, 40.0);
}

TEST_F(DoomLineSideElevationPainterRoomsTest, ASideWithoutPartsSaysItIsAnOpening)
{
    // Arrange: the back side of the step, 80 map units high
    const std::unique_ptr<DoomLineSideElevation> elevation(
        DoomLineSideElevation::ofLineSide(rooms(0, "-", 4, false), *images, 1));
    Gizmo2DDrawList out;

    // Action
    DoomLineSideElevationPainter::paintFrame(&out, *elevation, 800, 600, &TEN_PIXELS);

    // Assert
    const java::ArrayList<Gizmo2DDrawList::Primitive> p = out.getPrimitivesInDrawingOrder();
    ASSERT_EQ(6, p.size());
    expectLabel(p.get(4), "sideDef[1]  128 x 80", 656.0, 40.0);
    expectLabel(p.get(5), "opening", 656.0, 56.0 + 75.0);
}
