#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/render/dithering/Dithering.h"

static unsigned char pixels[47 * 19 * 3];
static unsigned char indices[47 * 19];

static unsigned long
hashBytes(const unsigned char *data, unsigned count)
{
    unsigned long hash = 2166136261UL;
    unsigned i;
    for (i = 0; i < count; i++) hash = ((hash ^ data[i]) * 16777619UL) & 0xffffffffUL;
    return hash;
}

static unsigned long
hashPalette(const Dithering::Palette &palette, unsigned count)
{
    unsigned long hash = 2166136261UL;
    unsigned i;
    for (i = 0; i < count * 3U; i++) hash = ((hash ^ (unsigned)palette.getRgb()[i]) * 16777619UL) & 0xffffffffUL;
    return hash;
}

static void
fillPixels()
{
    unsigned long i;
    for (i = 0; i < sizeof(pixels); i++) pixels[i] = (unsigned char)((i * 73UL + i / 7UL * 19UL + 11UL) % 256UL);
}

TEST(DitheringTest, PalettesAndConversionsMatchTheCppReference)
{
    // 1. Arrange
    const unsigned counts[3] = {2, 16, 256};
    const unsigned long expected[3][4] = {
        {0x82e89bfeUL, 0x20ce637dUL, 0xe6e355b9UL, 0x6476640cUL},
        {0x91e3e123UL, 0x48fded21UL, 0x99eab687UL, 0xd011121cUL},
        {0x4a6012d3UL, 0x919e026dUL, 0x738c2aecUL, 0x4bc57a28UL}
    };
    const Dithering::Method methods[3] = {Dithering::Nearest, Dithering::Ordered, Dithering::FloydSteinberg};
    fillPixels();

    // Action / Assert
    unsigned t, m;
    for (t = 0; t < 3; t++) {
        Dithering::Palette palette;
        ASSERT_TRUE(Dithering::optimizePalette(pixels, 47, 19, counts[t], &palette));
        ASSERT_EQ(expected[t][0], hashPalette(palette, counts[t]));
        for (m = 0; m < 3; m++) {
            ASSERT_TRUE(Dithering::convert(methods[m], pixels, 47, 19, palette, indices));
            ASSERT_EQ(expected[t][m + 1], hashBytes(indices, sizeof(indices)));
        }
    }
}

TEST(DitheringTest, OrderedRgb565MatchesTheCppReference)
{
    // 1. Arrange
    fillPixels();

    // Action
    Dithering::orderedRgb565(pixels, 47, 19);

    // Assert
    EXPECT_EQ(0x4292ca03UL, hashBytes(pixels, sizeof(pixels)));
}

VITRAL_TEST_MAIN()
