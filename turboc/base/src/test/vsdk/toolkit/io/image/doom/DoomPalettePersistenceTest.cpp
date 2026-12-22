#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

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
class DoomPalettePersistenceTest
{
  protected:
    /**
    The color of the palette in bytes
    */
    static void expectColor(const RGBColorPalette &palette, long index, long red, long green, long blue);
};

void DoomPalettePersistenceTest::expectColor(const RGBColorPalette &palette, long index, long red, long green, long blue)
{
    const ColorRgb *color = palette.getColorAt(index);
    ASSERT_NE(NULL, color);
    if (!EXPECT_EQ(red, ((long)(color->r() * 255.0 + 0.5))))
    {
        printf("color %ld\n", (long)(index));
    }
    if (!EXPECT_EQ(green, ((long)(color->g() * 255.0 + 0.5))))
    {
        printf("color %ld\n", (long)(index));
    }
    if (!EXPECT_EQ(blue, ((long)(color->b() * 255.0 + 0.5))))
    {
        printf("color %ld\n", (long)(index));
    }
    delete color;
}

TEST_F(DoomPalettePersistenceTest, ReadsTheFirstPaletteOfPlaypal)
{
    // Arrange
    const String path = DoomTestWads::pathOf("doom.wad");
    FilePersistenceElement *in = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if (in == NULL)
    {
        VITRAL_SKIP(DoomTestWads::notFound("doom.wad").c_str());
    }
    String problem;
    WadDirectory directory;
    ASSERT_TRUE(WadArchivePersistence::importDirectory(*in, &directory, &problem));
    const WadLump &playpal = directory.getLump(directory.findLump("PLAYPAL"));
    in->seek(playpal.getPosition());

    // Action
    RGBColorPalette *palette = DoomPalettePersistence::importPalette(*in, playpal.getSize(), &problem);
    in->close();
    delete in;

    // Assert
    ASSERT_NE((RGBColorPalette *)NULL, palette);
    EXPECT_EQ(256, palette->size());
    expectColor(*palette, 0, 0, 0, 0);
    expectColor(*palette, 1, 31, 23, 11);
    expectColor(*palette, 4, 255, 255, 255);
    delete palette;
}

TEST_F(DoomPalettePersistenceTest, ALumpShorterThanAPaletteIsNotRead)
{
    // Arrange
    ArrayList<unsigned char> bytes;
    for (long i = 0; i < 100; i++)
    {
        bytes.add(0);
    }
    FilePersistenceElement *in = FilePersistenceElement::ofBytes(&bytes.get(0), ((int)(bytes.size())));

    // Action: the message of the IOException of the cpp port is the problem reported
    String message;
    delete DoomPalettePersistence::importPalette(*in, ((long)(bytes.size())), &message);
    delete in;

    // Assert
    EXPECT_STREQ("DoomPalettePersistence: the lump is shorter than a palette", message.c_str());
}

VITRAL_TEST_MAIN()
