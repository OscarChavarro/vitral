#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/media/font/VgaFont.h"
#include "vsdk/toolkit/render/raster/VgaTextScreenDump.h"

/*
C++ counterpart of Java's `VgaTextScreenDumpTest`: the image of a screen of
text of the VGA, with a font of 2 rows in which the glyph of 'A' has only its
left pixel in its second row: the screen is all spaces, gray on black, but a
blinking 'A' yellow on blue in the column 79 of the row 24.
*/

static VgaFont createFont()
{
    ArrayList<unsigned char> rows;
    long i;

    for ( i = 0; i < VgaFont::GLYPHS * 2; i++ ) {
        rows.add(0);
    }
    rows.get('A' * 2 + 1) = 0x80;
    return VgaFont(rows, 2);
}

static ArrayList<unsigned char> createBytes()
{
    ArrayList<unsigned char> bytes;
    long i;

    for ( i = 0; i < VgaTextScreenDump::SIZE; i += 2 ) {
        bytes.add(' ');
        bytes.add(0x07);
    }
    const long cell = 2 * (24 * VgaTextScreenDump::COLUMNS + 79);
    bytes.get(cell) = 'A';
    bytes.get(cell + 1) = 0x9E;
    return bytes;
}

static long rgbAt(const RGBImageUncompressed& image, int x, int y)
{
    RGBPixel p;
    image.getPixelRgb(x, y, &p);
    return (((long)(p.getR() & 0xFF)) << 16) | ((long)(p.getG() & 0xFF) << 8) | (long)(p.getB() & 0xFF);
}

TEST(VgaTextScreenDumpTest, given_dump_when_cellsRead_then_theirCharactersAndColors)
{
    // Arrange
    const VgaTextScreenDump dump(createBytes());
    ArrayList<unsigned char> short3999 = createBytes();
    short3999.remove((long)(short3999.size() - 1));

    // Action and assert
    EXPECT_TRUE(dump.getProblem().isEmpty());
    EXPECT_EQ(dump.getCharacter(79, 24), 'A');
    EXPECT_EQ(dump.getForeground(79, 24), 0x0E);
    EXPECT_EQ(dump.getBackground(79, 24), 1);
    EXPECT_TRUE(dump.isBlinking(79, 24));
    EXPECT_EQ(dump.getCharacter(0, 0), ' ');
    EXPECT_FALSE(dump.isBlinking(0, 0));
    // C++ port note: Java throws IllegalArgumentException
    EXPECT_FALSE(VgaTextScreenDump(short3999).getProblem().isEmpty());
}

TEST(VgaTextScreenDumpTest, given_dumpAndFont_when_imageComputed_then_glyphsInTheirColors)
{
    // Arrange
    const VgaTextScreenDump dump(createBytes());
    const VgaFont font = createFont();

    // Action
    RGBImageUncompressed* shown = dump.computeImage(font, TRUE);
    RGBImageUncompressed* hidden = dump.computeImage(font, FALSE);

    // Assert
    ASSERT_TRUE(shown != NULL);
    ASSERT_TRUE(hidden != NULL);
    EXPECT_EQ(shown->getXSize(), 640);
    EXPECT_EQ(shown->getYSize(), 50);
    EXPECT_EQ(rgbAt(*shown, 632, 49), 0xFFFF55L);
    EXPECT_EQ(rgbAt(*shown, 632, 48), 0x0000AAL);
    EXPECT_EQ(rgbAt(*shown, 633, 49), 0x0000AAL);
    EXPECT_EQ(rgbAt(*shown, 0, 0), 0x000000L);
    EXPECT_EQ(rgbAt(*hidden, 632, 49), 0x0000AAL);
    delete shown;
    delete hidden;
}

TEST(VgaTextScreenDumpTest, given_viewport_when_scaled_then_largestWholeFactorCentered)
{
    // Action and assert
    EXPECT_EQ(VgaTextScreenDump::getScale(640, 400, 1920, 1080), 2);
    EXPECT_EQ(VgaTextScreenDump::getScale(640, 400, 2560, 1600), 4);
    EXPECT_EQ(VgaTextScreenDump::getScale(640, 400, 500, 300), 1);
    EXPECT_EQ(VgaTextScreenDump::getOffset(640, 2, 1920), 320);
    EXPECT_EQ(VgaTextScreenDump::getOffset(400, 2, 1080), 140);
    EXPECT_EQ(VgaTextScreenDump::getOffset(640, 1, 500), -70);
}

VITRAL_TEST_MAIN()
