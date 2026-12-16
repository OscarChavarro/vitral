#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevationPart.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"

/*
C++ counterpart of Java's `DoomLineSideElevationPainterTest`.
*/
static DoomLineSideElevationPart part(BOOLEAN scrolling)
{
    return DoomLineSideElevationPart(String("WALL"), 0.0, 64.0, 0.0, 32.0, 8.0, 72.0, 48.0, 16.0, scrolling,
                                     DoomMapDynamicState::MIDDLE);
}

TEST(DoomLineSideElevationPainterTest, TheRowsOfTheTextureGoUp)
{
    double uv[4];

    // Action
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(FALSE), 64, 128, 40, uv);

    // Assert: a part that does not scroll ignores the tic
    EXPECT_DOUBLE_EQ(8.0 / 64.0, uv[0]);
    EXPECT_DOUBLE_EQ(1.0 - 16.0 / 128.0, uv[1]);
    EXPECT_DOUBLE_EQ(72.0 / 64.0, uv[2]);
    EXPECT_DOUBLE_EQ(1.0 - 48.0 / 128.0, uv[3]);
}

TEST(DoomLineSideElevationPainterTest, AScrollingPartIsOneColumnFurtherAtEachTic)
{
    double uv[4];

    // Action and assert: it starts again with the width of the texture
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(TRUE), 64, 128, 10, uv);
    EXPECT_DOUBLE_EQ(18.0 / 64.0, uv[0]);
    DoomLineSideElevationPainter::calculateTextureCoordinates(part(TRUE), 64, 128, 74, uv);
    EXPECT_DOUBLE_EQ(18.0 / 64.0, uv[0]);
}

VITRAL_TEST_MAIN()
