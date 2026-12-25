#include <gtest/gtest.h>

#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/doom/wad/WadArchivePersistence.h"
#include "vsdk/toolkit/io/image/doom/DoomPalettePersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/io/geometry/doom/wad/DoomTestWads.h"

/**
The tests of DoomPalettePersistence, with their helpers.
*/
class DoomPalettePersistenceTest : public ::testing::Test
{
  protected:
    /**
    The color of the palette in bytes
    */
    static void expectColor(const RGBColorPalette &palette, int index, int red, int green, int blue);
};

void DoomPalettePersistenceTest::expectColor(const RGBColorPalette &palette, int index, int red, int green, int blue)
{
    const ColorRgb *color = palette.getColorAt(index);
    ASSERT_NE(nullptr, color);
    EXPECT_EQ(red, static_cast<int>(color->r() * 255.0 + 0.5)) << "color " << index;
    EXPECT_EQ(green, static_cast<int>(color->g() * 255.0 + 0.5)) << "color " << index;
    EXPECT_EQ(blue, static_cast<int>(color->b() * 255.0 + 0.5)) << "color " << index;
    delete color;
}

TEST_F(DoomPalettePersistenceTest, ReadsTheFirstPaletteOfPlaypal)
{
    // Arrange
    const java::String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == nullptr)
    {
        GTEST_SKIP() << DoomTestWads::notFound("doom.wad").c_str();
    }
    const WadDirectory directory = WadArchivePersistence::importDirectory(*in);
    const WadLump &playpal = directory.getLump(directory.findLump("PLAYPAL"));
    in->seek(playpal.getPosition());

    // Action
    RGBColorPalette *palette = DoomPalettePersistence::importPalette(*in, playpal.getSize());
    in->close();
    delete in;

    // Assert
    EXPECT_EQ(256, palette->size());
    expectColor(*palette, 0, 0, 0, 0);
    expectColor(*palette, 1, 31, 23, 11);
    expectColor(*palette, 4, 255, 255, 255);
    delete palette;
}

TEST_F(DoomPalettePersistenceTest, ALumpShorterThanAPaletteIsNotRead)
{
    // Arrange
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 100; i++)
    {
        bytes.add(0);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    java::String message;
    try
    {
        delete DoomPalettePersistence::importPalette(*in, static_cast<int>(bytes.size()));
    }
    catch (const java::IOException &e)
    {
        message = e.getMessage();
    }
    delete in;

    // Assert
    EXPECT_STREQ("DoomPalettePersistence: the lump is shorter than a palette", message.c_str());
}

TEST_F(DoomPalettePersistenceTest, ReadsAllThePalettesOfALump)
{
    // Arrange: 2 palettes whose color i is (i, 255 - i, 10) and (i, 255 - i, 20), and 5 bytes more
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 512; i++)
    {
        bytes.add(static_cast<unsigned char>(i & 0xFF));
        bytes.add(static_cast<unsigned char>(255 - (i & 0xFF)));
        bytes.add(i < 256 ? 10 : 20);
    }
    for (int i = 0; i < 5; i++)
    {
        bytes.add(0);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

    // Action
    java::ArrayList<RGBColorPalette *> palettes =
        DoomPalettePersistence::importPalettes(*in, static_cast<int>(bytes.size()));
    delete in;

    // Assert
    ASSERT_EQ(2, palettes.size());
    expectColor(*palettes.get(0), 7, 7, 248, 10);
    expectColor(*palettes.get(1), 200, 200, 55, 20);
    delete palettes.get(0);
    delete palettes.get(1);
}

TEST_F(DoomPalettePersistenceTest, APaletteThatIsNotThereIsReported)
{
    // Arrange: a palette and a half
    java::ArrayList<unsigned char> bytes;
    for (int i = 0; i < 768 + 384; i++)
    {
        bytes.add(0);
    }

    for (int length : {100, 2 * 768})
    {
        FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), static_cast<int>(bytes.size()));

        // Action
        java::String message;
        try
        {
            DoomPalettePersistence::importPalettes(*in, length);
        }
        catch (const java::IOException &e)
        {
            message = e.getMessage();
        }
        delete in;

        // Assert
        EXPECT_STREQ(length == 100 ? "DoomPalettePersistence: the lump is shorter than a palette"
                                   : "DoomPalettePersistence: can not read the lump",
                     message.c_str());
    }
}
