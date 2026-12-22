#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafTestFixtures.h"
#include "vsdk/toolkit/environment/scene/doom/DoomBspLineSegmentElevation.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/render/doom/DoomBspLineSegmentElevationPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"

/*
C++ counterpart of Java's `DoomBspLineSegmentElevationPainterTest`: the seg 0
of DoomBspLeafTestFixtures::splitLines, the right half of the top line of the
room, over the wall of its side in a viewport of 1000 x 800 pixels: the side
is 128 x 128 map units, 300 pixels wide (0.3 of the viewport), so a map unit
is 300 / 128 pixels and the frame goes from 676 to 976 and from 56 to 356.
*/
static const double EPS = 1.0e-6;

class TenPixelTextMeasurer : public InputGizmo2DPainter::TextMeasurer {
  public:
    int getTextWidth(const String& text, int /*fontSize*/) const
    {
        return 10 * (int)text.length();
    }

    int getTextHeight(int fontSize) const
    {
        return fontSize;
    }
};

/**
Images without textures or flats, owned by the caller: the walls of the room
have none
*/
static DoomMapMedia* media()
{
    ArrayList<unsigned char> indexes;
    indexes.add(0);
    return new DoomMapMedia(new RGBColorPalette(), ArrayList<String>(), ArrayList<DoomPicture>(),
                            ArrayList<String>(), ArrayList<DoomPicture>(), DoomPicture(1, 1, 0, 0, indexes, indexes));
}

/// The elevation of the seg 0, owned by the caller
static DoomBspLineSegmentElevation* elevation()
{
    DoomMapMedia* images = media();
    DoomBspLineSegmentElevation* made =
        new DoomBspLineSegmentElevation(DoomBspLeafTestFixtures::splitLines(), *images, 0);
    delete images;
    return made;
}

TEST(DoomBspLineSegmentElevationPainterTest, given_lineSegment_when_spanPlaced_then_itsPartOfTheFrameOfItsSide)
{
    double span[4];
    DoomBspLineSegmentElevation* seg = elevation();

    // Action
    DoomBspLineSegmentElevationPainter::calculateSpanRectangle(*seg, 1000, 800, span);
    delete seg;

    // Assert
    EXPECT_NEAR(span[0], 826.0, EPS);
    EXPECT_NEAR(span[1], 56.0, EPS);
    EXPECT_NEAR(span[2], 976.0, EPS);
    EXPECT_NEAR(span[3], 356.0, EPS);
}

TEST(DoomBspLineSegmentElevationPainterTest, given_lineSegment_when_spanPainted_then_veilCutFrameAndName)
{
    // Arrange
    TenPixelTextMeasurer measurer;
    Gizmo2DDrawList list;
    DoomBspLineSegmentElevation* seg = elevation();

    // Action
    DoomBspLineSegmentElevationPainter::paintSpan(&list, *seg, 1000, 800, &measurer);
    delete seg;

    // Assert: the veil over the left half (the right one is the seg), the cut of the node, the four sides of the
    // frame and the name under it
    const ArrayList<Gizmo2DDrawList::Primitive> primitives = list.getPrimitivesInDrawingOrder();
    ASSERT_EQ(primitives.size(), 7);
    EXPECT_TRUE(primitives.get(0).getKind() == Gizmo2DDrawList::Kind::POLYGON);
    EXPECT_NEAR(primitives.get(0).getX(0), 676.0, EPS);
    EXPECT_NEAR(primitives.get(0).getX(1), 826.0, EPS);
    EXPECT_NEAR(primitives.get(0).getOpacity(), DoomBspLineSegmentElevationPainter::VEIL_OPACITY, EPS);
    EXPECT_TRUE(primitives.get(1).getKind() == Gizmo2DDrawList::Kind::LINE);
    EXPECT_NEAR(primitives.get(1).getX(0), 826.0, EPS);
    EXPECT_NEAR(primitives.get(1).getColor().getR(), 0.0, EPS);
    EXPECT_NEAR(primitives.get(2).getColor().getR(), 1.0, EPS);
    EXPECT_STREQ(primitives.get(6).getText().c_str(), "seg[0]  offset 64, length 64");
    EXPECT_NEAR(primitives.get(6).getY(0), 356.0 + 8.0 + 10.0, EPS);
}

VITRAL_TEST_MAIN()
