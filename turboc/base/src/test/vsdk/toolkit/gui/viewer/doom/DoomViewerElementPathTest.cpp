#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerElementPath.h"
#include "vsdk/toolkit/gui/viewer/doom/DoomViewerPaletteSelection.h"

/*
C++ counterpart of Java's `DoomViewerElementPathTest`: the element paths of
the palettes of a WAD (`doc/assetViewerContract.md`).
*/

/// The lump, palette and color of the selection of a path, or "null"
static String parse(const char* elementName, const char* type)
{
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(elementName, type);
    String text("null");
    if ( selection != NULL ) {
        text = selection->getLump();
        text += " ";
        text += String::valueOf(selection->getPalette());
        text += " ";
        text += String::valueOf(selection->getColor());
        delete selection;
    }
    return text;
}

TEST(DoomViewerElementPathTest, given_lumpOfPalettes_when_parsed_then_itsFirstPalette)
{
    // 1. Arrange
    const char* elementName = "wad.contents.PLAYPAL";

    // Action
    String selection = parse(elementName, "RGBColorPalette[]");
    String otherLump = parse("wad.contents.COLORMAP", "DoomColorMaps");

    // Assert
    EXPECT_STREQ(selection.c_str(), "PLAYPAL 0 -1");
    EXPECT_STREQ(otherLump.c_str(), "null");
}

TEST(DoomViewerElementPathTest, given_paletteAndColor_when_parsed_then_theirIndexes)
{
    // 1. Arrange
    const char* palette = "wad.contents.PLAYPAL.palette[3]";
    const char* color = "wad.contents.PLAYPAL.palette[3].color[12]";
    const char* component = "wad.contents.PLAYPAL.palette[3].color[12].red";

    // Action
    DoomViewerPaletteSelection* selection = DoomViewerElementPath::paletteOf(palette, "RGBColorPalette");

    // Assert
    ASSERT_TRUE(selection != NULL);
    EXPECT_STREQ(selection->getPaletteName().c_str(), "palette[3]");
    delete selection;
    EXPECT_STREQ(parse(palette, "RGBColorPalette").c_str(), "PLAYPAL 3 -1");
    EXPECT_STREQ(parse(color, "RGBPixel").c_str(), "PLAYPAL 3 12");
    EXPECT_STREQ(parse(component, "UINT8").c_str(), "PLAYPAL 3 12");
}

TEST(DoomViewerElementPathTest, given_otherPaths_when_parsed_then_nothing)
{
    // 1. Arrange
    const char* paths[] = {
        "wad", "wad.header", "md2.contents.PLAYPAL.palette[0]", "wad.contents.E1M1.things[3]",
        "wad.contents.PLAYPAL.palette[x]", "wad.contents.PLAYPAL.palette[0].pixel[1]",
        "wad.contents.PLAYPAL.palette[99999999999]"
    };
    int i;

    // Action and assert
    for ( i = 0; i < 7; i++ ) {
        EXPECT_STREQ(parse(paths[i], "RGBColorPalette").c_str(), "null");
    }
}

VITRAL_TEST_MAIN()
