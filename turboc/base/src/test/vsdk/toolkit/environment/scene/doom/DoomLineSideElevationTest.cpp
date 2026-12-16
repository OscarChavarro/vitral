#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomLineSideElevation.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapTestScene.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/DoomMapPersistence.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomMapMediaPersistence.h"
#include "vsdk/toolkit/render/doom/DoomLineSideElevationPainter.h"

/*
C++ counterpart of Java's `DoomLineSideElevationTest`, with the rooms of
DoomMapSurfacesTest.
*/
static void expectPlace(const DoomLineSideElevationPart& part, double start, double end, double bottom, double top)
{
    EXPECT_DOUBLE_EQ(start, part.getStart());
    EXPECT_DOUBLE_EQ(end, part.getEnd());
    EXPECT_DOUBLE_EQ(bottom, part.getBottom());
    EXPECT_DOUBLE_EQ(top, part.getTop());
}

/// The elevation of a side of the rooms, owned by the caller
static DoomLineSideElevation* elevationOf(long flags, const char* middle, long rowOffset, long lineSide)
{
    DoomMapMedia* images = DoomMapTestScene::media();
    DoomLineSideElevation* elevation = DoomLineSideElevation::ofLineSide(
        DoomMapTestScene::rooms(flags, middle, rowOffset, FALSE), *images, lineSide);
    delete images;
    return elevation;
}

TEST(DoomLineSideElevationTest, ASideOfALineOfTwoSidesHasItsUpperAndItsLowerParts)
{
    // Action
    DoomLineSideElevation* elevation = elevationOf(0, "-", 4, 0);

    // Assert: as long as the line and as high as the room in front, with the opening from 16 to 96
    ASSERT_TRUE(elevation != NULL);
    EXPECT_DOUBLE_EQ(128.0, elevation->getLength());
    EXPECT_DOUBLE_EQ(0.0, elevation->getFloor());
    EXPECT_DOUBLE_EQ(128.0, elevation->getHeight());
    ASSERT_EQ(2, elevation->getParts().size());
    const DoomLineSideElevationPart& upper = elevation->getParts().get(0);
    EXPECT_STREQ("UP", upper.getImage().c_str());
    expectPlace(upper, 0.0, 128.0, 96.0, 128.0);
    EXPECT_DOUBLE_EQ(8.0, upper.getFirstColumn());
    EXPECT_DOUBLE_EQ(136.0, upper.getLastColumn());
    EXPECT_DOUBLE_EQ(68.0, upper.getBottomRow());
    EXPECT_DOUBLE_EQ(36.0, upper.getTopRow());
    EXPECT_FALSE(upper.isScrolling());
    EXPECT_STREQ("LOW", elevation->getParts().get(1).getImage().c_str());
    expectPlace(elevation->getParts().get(1), 0.0, 128.0, 0.0, 16.0);
    delete elevation;
}

TEST(DoomLineSideElevationTest, TheNamesOfTheTexturesAreAtTheMiddleOfTheirParts)
{
    double large[3];
    double tiny[3];

    // Arrange: the upper part goes from 96 to 128 and the lower one from 0 to 16; the middle has no texture
    DoomLineSideElevation* elevation = elevationOf(0, "-", 4, 0);
    const int top = DoomLineSideElevationPainter::MARGIN + DoomLineSideElevationPainter::NAME_HEIGHT;
    ASSERT_TRUE(elevation != NULL);

    // Action: with 2 pixels for each map unit, and so small that both names would overlap
    DoomLineSideElevationPainter::calculateTextureNameHeights(*elevation, 2.0, large);
    DoomLineSideElevationPainter::calculateTextureNameHeights(*elevation, 0.125, tiny);

    // Assert
    EXPECT_STREQ("UP", elevation->getTextureName(DoomMapDynamicState::UPPER).c_str());
    EXPECT_STREQ("-", elevation->getTextureName(DoomMapDynamicState::MIDDLE).c_str());
    EXPECT_STREQ("LOW", elevation->getTextureName(DoomMapDynamicState::LOWER).c_str());
    EXPECT_DOUBLE_EQ(top + 32.0, large[DoomMapDynamicState::UPPER]);
    EXPECT_TRUE(Double::isNaN(large[DoomMapDynamicState::MIDDLE]));
    EXPECT_DOUBLE_EQ(top + 240.0, large[DoomMapDynamicState::LOWER]);
    EXPECT_DOUBLE_EQ(tiny[DoomMapDynamicState::UPPER] + DoomLineSideElevationPainter::NAME_STEP,
                     tiny[DoomMapDynamicState::LOWER]);
    delete elevation;
}

TEST(DoomLineSideElevationTest, TheBackSideOfTheStepHasNoParts)
{
    // Action: the room behind is higher and deeper, so nothing hides it
    DoomLineSideElevation* elevation = elevationOf(0, "-", 4, 1);

    // Assert
    ASSERT_TRUE(elevation != NULL);
    EXPECT_DOUBLE_EQ(80.0, elevation->getHeight());
    EXPECT_EQ(0, elevation->getParts().size());
    delete elevation;
}

TEST(DoomLineSideElevationTest, AMaskedPartIsInItsPlace)
{
    // Action: MASK (4 x 8) stands on the higher floor (16)
    DoomLineSideElevation* elevation = elevationOf(DoomLineFlag::LOWER_TEXTURE_UNPEGGED, "MASK", 0, 0);

    // Assert: after the upper and the lower parts, its first column from 16 to 24
    ASSERT_TRUE(elevation != NULL);
    ASSERT_TRUE(elevation->getParts().size() > 2);
    const DoomLineSideElevationPart& first = elevation->getParts().get(2);
    EXPECT_STREQ("MASK", first.getImage().c_str());
    expectPlace(first, 0.0, 1.0, 16.0, 24.0);
    EXPECT_DOUBLE_EQ(0.0, first.getTopRow());
    EXPECT_DOUBLE_EQ(8.0, first.getBottomRow());
    delete elevation;
}

TEST(DoomLineSideElevationTest, TheSideThatNoLineHasGivesNone)
{
    // Action and assert
    EXPECT_TRUE(elevationOf(0, "-", 4, 7) == NULL);
}

TEST(DoomLineSideElevationTest, TheComputersOfE1M1ScrollInTheirFrontSide)
{
    long i;
    BOOLEAN scrollingSurfaces = FALSE;

    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement* in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( in == NULL ) {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    DoomMap map;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const long index = directory.findLump("E1M1");
    ASSERT_TRUE(DoomMapPersistence::importMap(*in, directory, index, DoomSkyBackground("F_SKY1", "SKY1"), &map,
                                              &problem));
    DoomMapMedia* images = DoomMapMediaPersistence::importMedia(*in, directory, map, &problem);
    in->close();
    delete in;
    ASSERT_TRUE(images != NULL);

    // Action: the line 348 has the special 48 and the sides 483 and 484
    DoomLineSideElevation* front = DoomLineSideElevation::ofLineSide(map, *images, 483);
    const DoomMapSurfaces surfaces(map, *images);
    for ( i = 0; i < surfaces.getSurfaceCount(); i++ ) {
        scrollingSurfaces = scrollingSurfaces || surfaces.getSurface(i).isScrolling();
    }

    // Assert
    ASSERT_TRUE(front != NULL);
    EXPECT_STREQ("TEKWALL1", front->getParts().get(0).getImage().c_str());
    EXPECT_TRUE(front->getParts().get(0).isScrolling());
    EXPECT_TRUE(scrollingSurfaces);
    DoomLineSideElevation* still = DoomLineSideElevation::ofLineSide(map, *images, 0);
    ASSERT_TRUE(still != NULL);
    EXPECT_FALSE(still->getParts().get(0).isScrolling());
    delete still;
    delete front;
    delete images;
}

VITRAL_TEST_MAIN()
