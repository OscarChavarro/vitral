#include <math.h>
#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayInputStream.h"
#include "java/io/InputStreamReader.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/image/RGBColorPalettePersistence.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"

// Palettes read from GIMP texts and from raw bytes, with components from 0 to 1.

static long
toByte(double component)
{
    return (long)floor(component * 255 + 0.5);
}

// True when the colors are the "r g b" lines, with the components scaled to
// bytes; the palette is deleted
static BOOLEAN
hasColors(RGBColorPalette *palette, const char *expected)
{
    char text[256];
    int length = 0;
    int i;

    text[0] = '\0';
    for ( i = 0; i < palette->size() && length < 200; i++ ) {
        ColorRgb *color = palette->getColorAt(i);
        sprintf(text + length, "%ld %ld %ld\n", toByte(color->getR()),
            toByte(color->getG()), toByte(color->getB()));
        length = (int)strlen(text);
        delete color;
    }
    delete palette;
    return strcmp(text, expected) == 0 ? TRUE : FALSE;
}

static RGBColorPalette *
gimpPalette(const char *text)
{
    ByteArrayInputStream bytes((const unsigned char *)text, (int)strlen(text));
    InputStreamReader reader(bytes);
    return RGBColorPalettePersistence::importGimpPalette(reader);
}

// A stream that tells whether it was closed
class ClosingStream : public ByteArrayInputStream {
  public:
    BOOLEAN closed;

    ClosingStream(const unsigned char *buffer, int length)
        : ByteArrayInputStream(buffer, length), closed(FALSE) {}

    void close() { closed = TRUE; }
};

TEST(RGBColorPalettePersistenceTest, given_gimpPalette_when_importing_then_readsTheLinesThatStartWithThreeNumbers)
{
    // 1. Arrange
    const char *text = "GIMP Palette\n"
        "Name: Test 2\n"
        "Columns: 3\n"
        "# 1 2 3\n"
        "255 0 0\tRed\n"
        "  0,128 , 255 Sky 2\n"
        "51 102 153 204\n"
        "12 34\n";

    // Action
    RGBColorPalette *palette = gimpPalette(text);
    ColorRgb *color = palette->getColorAt(2);
    const double red = color->getR();
    delete color;

    // Assert
    EXPECT_TRUE(hasColors(palette, "255 0 0\n0 128 255\n51 102 153\n"));
    EXPECT_DOUBLE_EQ(0.2, red);
}

TEST(RGBColorPalettePersistenceTest, given_readerThatFails_when_importingAGimpPalette_then_keepsTheColorsRead)
{
    // Action
    // Java throws IOException; here a reading error ends the stream
    RGBColorPalette *palette = gimpPalette("10 20 30\n40 50");

    // Assert
    EXPECT_TRUE(hasColors(palette, "10 20 30\n"));
}

TEST(RGBColorPalettePersistenceTest, given_rawBytes_when_importing_then_readsAColorByTrioAndClosesTheStream)
{
    // 1. Arrange
    const unsigned char bytes[] = {255, 0, 51, 0, 128, 255, 7, 8};
    ClosingStream source(bytes, 8);

    // Action
    RGBColorPalette *palette = RGBColorPalettePersistence::importRawPalette(source);
    ColorRgb *color = palette->getColorAt(0);
    const double red = color->getR();
    delete color;

    // Assert
    EXPECT_TRUE(hasColors(palette, "255 0 51\n0 128 255\n"));
    EXPECT_EQ(1.0, red);
    EXPECT_TRUE(source.closed);
}

VITRAL_TEST_MAIN()
