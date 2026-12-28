#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/ByteArrayOutputStream.h"
#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

// Images read from PPM, Targa and DDS files, with 8.3 names in the folder of the
// temporary files.

static String
writtenFile(const char *name, const unsigned char *content, int length)
{
    const String path = vitralTestTempDir() + name;
    FILE *fd = fopen(path.c_str(), "wb");
    if ( fd != NULL ) {
        fwrite(content, 1, length, fd);
        fclose(fd);
    }
    return path;
}

// True when the pixel has the components
static BOOLEAN
hasRgb(RGBImageUncompressed *image, int x, int y, int r, int g, int b)
{
    RGBPixel *p = image->getPixelRgb(x, y);
    const BOOLEAN equal = ((p->getR() & 0xff) == r && (p->getG() & 0xff) == g &&
        (p->getB() & 0xff) == b) ? TRUE : FALSE;
    delete p;
    return equal;
}

// True when the pixel has the components
static BOOLEAN
hasRgba(RGBAImageUncompressed *image, int x, int y, int r, int g, int b, int a)
{
    RGBAPixel p;
    image->getPixelRgba(x, y, &p);
    return ((p.getR() & 0xff) == r && (p.getG() & 0xff) == g && (p.getB() & 0xff) == b &&
        (p.getA() & 0xff) == a) ? TRUE : FALSE;
}

// A targa header: no identification text unless given, no color map
static void
targaHeader(unsigned char *header, int idLength, int colorMapType, int type,
    int colorMapLength, int width, int height, int depth, int descriptor)
{
    memset(header, 0, 18);
    header[0] = (unsigned char)idLength;
    header[1] = (unsigned char)colorMapType;
    header[2] = (unsigned char)type;
    header[5] = (unsigned char)(colorMapLength & 0xff);
    header[6] = (unsigned char)(colorMapLength >> 8);
    header[7] = 24;
    header[12] = (unsigned char)(width & 0xff);
    header[13] = (unsigned char)(width >> 8);
    header[14] = (unsigned char)(height & 0xff);
    header[15] = (unsigned char)(height >> 8);
    header[16] = (unsigned char)depth;
    header[17] = (unsigned char)descriptor;
}

// A DDS header of 4x4 pixels with DXT1 blocks, and 8 bytes of blocks
static void
ddsFile(unsigned char *data)
{
    memset(data, 0, 136);
    memcpy(data, "DDS ", 4);
    data[4] = 124;
    data[12] = 4;
    data[16] = 4;
    data[80] = 0x04;
    memcpy(data + 84, "DXT1", 4);
}

TEST(ImagePersistenceTest, given_ppmWithComments_when_importing_then_readsItsRowsFromTheTop)
{
    // 1. Arrange
    const char *header = "P6\n# made by hand\n  # indented comment\n2 2\n255\n";
    unsigned char content[128];
    const int headerLength = (int)strlen(header);
    int i;
    memcpy(content, header, headerLength);
    for ( i = 0; i < 12; i++ ) {
        content[headerLength + i] = (unsigned char)(i + 1);
    }
    const String path = writtenFile("ipcoment.ppm", content, headerLength + 12);

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(File(path.c_str()));

    // Assert
    // The first row of the file is the top one of the image (y = 0)
    ASSERT_TRUE(image != NULL);
    EXPECT_EQ(2, image->getXSize());
    EXPECT_EQ(2, image->getYSize());
    EXPECT_TRUE(hasRgb(image, 0, 0, 1, 2, 3));
    EXPECT_TRUE(hasRgb(image, 1, 0, 4, 5, 6));
    EXPECT_TRUE(hasRgb(image, 0, 1, 7, 8, 9));
    EXPECT_TRUE(hasRgb(image, 1, 1, 10, 11, 12));
    delete image;
    remove(path.c_str());
}

TEST(ImagePersistenceTest, given_filesThatAreNotImages_when_importing_then_givesEmptyImages)
{
    // 1. Arrange
    const char *text = "P3\n1 1\n255\n0 0 0\n";
    const String path = writtenFile("ipplain.ppm", (const unsigned char *)text, (int)strlen(text));

    // Action
    // Java throws ImageNotRecognizedException; here the image is empty
    RGBImageUncompressed *image = ImagePersistence::importRGB(File(path.c_str()));

    // Assert
    ASSERT_TRUE(image != NULL);
    EXPECT_EQ(0, image->getXSize());
    delete image;
    remove(path.c_str());
}

TEST(ImagePersistenceTest, given_uncompressedTarga_when_importing_then_skipsItsTextAndColorMap)
{
    // 1. Arrange
    // 24 bits, rows from the bottom, an identification text of 2 bytes
    // and a color map of 2 entries of 3 bytes that is not used
    static const unsigned char body[] = {
        'i', 'd', 9, 9, 9, 9, 9, 9,
        3, 2, 1, 6, 5, 4,
        9, 8, 7, 12, 11, 10};
    unsigned char content[18 + sizeof(body)];
    targaHeader(content, 2, 1, 2, 2, 2, 2, 24, 0);
    memcpy(content + 18, body, sizeof(body));
    const String path = writtenFile("iprgb.tga", content, (int)sizeof(content));

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(File(path.c_str()));
    RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(File(path.c_str()));

    // Assert
    ASSERT_TRUE(image != NULL);
    ASSERT_TRUE(imageRgba != NULL);
    EXPECT_TRUE(hasRgb(image, 0, 1, 1, 2, 3));
    EXPECT_TRUE(hasRgb(image, 1, 1, 4, 5, 6));
    EXPECT_TRUE(hasRgb(image, 0, 0, 7, 8, 9));
    EXPECT_TRUE(hasRgb(image, 1, 0, 10, 11, 12));
    EXPECT_TRUE(hasRgba(imageRgba, 1, 0, 10, 11, 12, 255));
    delete image;
    delete imageRgba;
    remove(path.c_str());
}

TEST(ImagePersistenceTest, given_runLengthTargaFromTheTop_when_importing_then_expandsItsPackets)
{
    // 1. Arrange
    // 32 bits, rows from the top: a pixel repeated 3 times and 2 pixels
    static const unsigned char body[] = {
        0x82, 3, 2, 1, 128,
        0x01, 6, 5, 4, 255, 9, 8, 7, 0};
    unsigned char content[18 + sizeof(body)];
    targaHeader(content, 0, 0, 10, 0, 5, 1, 32, 0x28);
    memcpy(content + 18, body, sizeof(body));
    const String path = writtenFile("iprle.tga", content, (int)sizeof(content));
    ImagePersistenceTarga targa;

    // Action
    RGBAImageUncompressed *image = targa.importRGBA(File(path.c_str()));
    RGBImageUncompressed *imageRgb = targa.importRGB(File(path.c_str()));

    // Assert
    ASSERT_TRUE(image != NULL);
    ASSERT_TRUE(imageRgb != NULL);
    EXPECT_EQ(targa.getXSize(), 5);
    EXPECT_EQ(targa.getYSize(), 1);
    EXPECT_EQ(targa.getPixelDepth(), 32);
    EXPECT_EQ(targa.getTexture().size(), 20);
    EXPECT_TRUE(hasRgba(image, 0, 0, 1, 2, 3, 128));
    EXPECT_TRUE(hasRgba(image, 2, 0, 1, 2, 3, 128));
    EXPECT_TRUE(hasRgba(image, 3, 0, 4, 5, 6, 255));
    EXPECT_TRUE(hasRgba(image, 4, 0, 7, 8, 9, 0));
    EXPECT_TRUE(hasRgb(imageRgb, 4, 0, 7, 8, 9));
    delete image;
    delete imageRgb;
    remove(path.c_str());
}

TEST(ImagePersistenceTest, given_unsupportedOrTruncatedTargas_when_importing_then_givesNoImage)
{
    // 1. Arrange
    // Java throws ImageNotRecognizedException; here the image is null. Each
    // file is a header (type, color map type, width, height, depth) and
    // some pixel bytes, or the first 3 bytes of a header
    static const int headers[][5] = {
        {1, 1, 1, 1, 8}, {9, 1, 1, 1, 8}, {3, 0, 1, 1, 8}, {11, 0, 1, 1, 8},
        {5, 0, 1, 1, 24}, {2, 0, 1, 1, 16}, {2, 0, 2, 2, 24}, {10, 0, 2, 2, 24},
        {2, 0, 0, 0, 0}};
    static const unsigned char shortPixels[] = {1, 2, 3};
    static const unsigned char shortPackets[] = {0x81, 1, 2, 3};
    ImagePersistenceTarga targa;
    int i;

    for ( i = 0; i < 9; i++ ) {
        unsigned char content[22];
        int length = 18;
        targaHeader(content, 0, headers[i][1], headers[i][0], 0,
            headers[i][2], headers[i][3], headers[i][4], 0);
        if ( i == 6 ) {
            memcpy(content + 18, shortPixels, 3);
            length = 21;
        }
        else if ( i == 7 ) {
            memcpy(content + 18, shortPackets, 4);
            length = 22;
        }
        else if ( i == 8 ) {
            length = 3;
        }
        const String path = writtenFile("ipbad.tga", content, length);

        // Action
        RGBImageUncompressed *image = targa.importRGB(File(path.c_str()));

        // Assert
        EXPECT_TRUE(image == NULL);
        delete image;
        remove(path.c_str());
    }
}

TEST(ImagePersistenceTest, given_ddsFiles_when_importing_then_keepsTheirCompressedBlocks)
{
    // 1. Arrange
    unsigned char content[160];
    ddsFile(content);
    memset(content + 128, 0, 32);
    content[16] = 8;
    content[87] = '5';
    content[128] = 7;
    const String path = writtenFile("ipimage.dds", content, 160);

    // Action
    // A DDS file gives a compressed image
    Image *image = ImagePersistence::importImage(File(path.c_str()));

    // Assert
    ASSERT_TRUE(image != NULL);
    RGBAImageCompressed *compressed = (RGBAImageCompressed *)image;
    EXPECT_EQ(8, compressed->getXSize());
    EXPECT_EQ(4, compressed->getYSize());
    EXPECT_EQ((int)RGBAImageCompressed::COMPRESSION_DXT5, compressed->getCompressionFormat());
    /// OWN: deleted in this test.
    char *raw = compressed->getRawImage();
    EXPECT_EQ(7, raw[0]);
    delete[] raw;
    delete image;
    remove(path.c_str());
}

TEST(ImagePersistenceTest, given_wrongDdsFiles_when_importing_then_givesNoImage)
{
    // 1. Arrange
    unsigned char content[136];
    int i;
    ddsFile(content);
    const String validPath = writtenFile("ipvalid.dds", content, 136);

    // Action
    Image *valid = ImagePersistence::importImage(File(validPath.c_str()));

    // Assert
    ASSERT_TRUE(valid != NULL);
    EXPECT_EQ((int)RGBAImageCompressed::COMPRESSION_DXT1,
        ((RGBAImageCompressed *)valid)->getCompressionFormat());
    delete valid;
    remove(validPath.c_str());
    for ( i = 0; i < 6; i++ ) {
        int length = 136;
        ddsFile(content);
        if ( i == 0 ) {
            length = 100;
        }
        else if ( i == 1 ) {
            content[3] = 'X';
        }
        else if ( i == 2 ) {
            content[4] = 100;
        }
        else if ( i == 3 ) {
            content[80] = 0x40;
        }
        else if ( i == 4 ) {
            content[87] = '2';
        }
        else {
            content[16] = 8;
        }
        // Java throws ImageNotRecognizedException; here there is no image
        const String path = writtenFile("ipwrong.dds", content, length);
        Image *image = ImagePersistence::importImage(File(path.c_str()));
        EXPECT_TRUE(image == NULL);
        delete image;
        remove(path.c_str());
    }
}

TEST(ImagePersistenceTest, given_compressedDds_when_importingRgba_then_itsFirstRowIsTheFirstOneInMemory)
{
    // 1. Arrange: the first row of the block has its first color, red, and the others the second one, blue
    const unsigned char red[] = {255, 0, 0, 255};
    const unsigned char blue[] = {0, 0, 255, 255};
    unsigned char content[136];
    ddsFile(content);
    content[128] = 0x00;
    content[129] = 0xf8;
    content[130] = 0x1f;
    content[131] = 0x00;
    content[132] = 0x00;
    content[133] = content[134] = content[135] = 0x55;
    const String path = writtenFile("iprows.dds", content, 136);

    // Action
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *image = ImagePersistence::importRGBA(File(path.c_str()));
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *missing = ImagePersistence::importRGBA(File("ipmissin.dds"));
    remove(path.c_str());

    // Assert
    ASSERT_TRUE(image != NULL);
    EXPECT_EQ(4, image->getXSize());
    EXPECT_EQ(4, image->getYSize());
    EXPECT_EQ(0, memcmp(image->getRawImageDirectBuffer(), red, 4));
    EXPECT_EQ(0, memcmp(image->getRawImageDirectBuffer() + 16, blue, 4));
    EXPECT_TRUE(missing == NULL);
    delete missing;
    delete image;
}

TEST(ImagePersistenceTest, given_ddsOfPlainColorsOrGrays_when_importing_then_isNotCompressed)
{
    // 1. Arrange: 2 x 1 pixels of blue, green, red and alpha, and of 8 bits
    const unsigned char expectedColors[] = {3, 2, 1, 4, 7, 6, 5, 8};
    const unsigned char expectedGrays[] = {1, 1, 1, 255, 2, 2, 2, 255};
    unsigned char colors[136];
    unsigned char grays[136];
    ddsFile(colors);
    colors[12] = 1;
    colors[16] = 2;
    colors[80] = 0x41;
    memcpy(grays, colors, 136);
    colors[88] = 32;
    colors[94] = 0xff;
    colors[97] = 0xff;
    colors[100] = 0xff;
    colors[107] = 0xff;
    grays[88] = 8;
    for ( int i = 0; i < 8; i++ ) {
        colors[128 + i] = (unsigned char)(i + 1);
        grays[128 + i] = (unsigned char)(i + 1);
    }
    const String colorPath = writtenFile("ipcolors.dds", colors, 136);
    const String grayPath = writtenFile("ipgrays.dds", grays, 136);

    // Action
    /// OWN: deleted at the end of the test.
    Image *color = ImagePersistence::importImage(File(colorPath.c_str()));
    /// OWN: deleted at the end of the test.
    RGBAImageUncompressed *gray = ImagePersistence::importRGBA(File(grayPath.c_str()));
    remove(colorPath.c_str());
    remove(grayPath.c_str());

    // Assert
    ASSERT_TRUE(color != NULL && gray != NULL);
    ASSERT_TRUE(color->instanceOf(RGBAImageUncompressed::CLASS));
    EXPECT_EQ(0, memcmp(color->getRawImageDirectBuffer(), expectedColors, 8));
    EXPECT_EQ(0, memcmp(gray->getRawImageDirectBuffer(), expectedGrays, 8));
    delete gray;
    delete color;
}

TEST(ImagePersistenceTest, given_indexedImage_when_exportingPng8bitIndexed_then_writesItsPaletteAndIndexes)
{
    // 1. Arrange
    // The color i is (10 i, 255 - i, 7); the index 200 is beyond the palette
    static const int indexes[] = {0, 1, 2, 3, 4, 200};
    RGBColorPalette *palette = new RGBColorPalette();
    int i;
    if ( !ImagePersistence::isPngExportAvailable() ) {
        delete palette;
        return;
    }
    palette->init(5);
    for ( i = 0; i < 5; i++ ) {
        palette->setColorAt(i, 10 * i / 255.0, (255 - i) / 255.0, 7 / 255.0);
    }
    IndexedColorImageUncompressed image(palette);
    image.init(3, 2);
    for ( i = 0; i < 6; i++ ) {
        image.putPixel(i % 3, i / 3, (char)indexes[i]);
    }
    const String path = vitralTestTempDir() + "ipindex.png";
    ByteArrayOutputStream os;

    // Action
    const BOOLEAN exportedToFile = ImagePersistence::exportPNG_8bitIndexed(File(path.c_str()), &image);
    const BOOLEAN exported = ImagePersistence::exportPNG_8bitIndexed(os, &image);
    RGBImageUncompressed *imported = ImagePersistence::importRGB(File(path.c_str()));
    remove(path.c_str());

    // Assert
    // The signature, IHDR (8 bits, color type 3), then PLTE with its 5 colors
    ASSERT_TRUE(exportedToFile);
    ASSERT_TRUE(exported);
    ASSERT_TRUE(os.size() > 60);
    const unsigned char *bytes = os.toByteArray();
    EXPECT_EQ(8, (int)bytes[24]);
    EXPECT_EQ(3, (int)bytes[25]);
    EXPECT_EQ(15, (int)bytes[36]);
    EXPECT_EQ(0, memcmp("PLTE", bytes + 37, 4));
    for ( i = 0; i < 5; i++ ) {
        EXPECT_EQ(10 * i, (int)bytes[41 + 3 * i]);
        EXPECT_EQ(255 - i, (int)bytes[42 + 3 * i]);
        EXPECT_EQ(7, (int)bytes[43 + 3 * i]);
    }
    ASSERT_TRUE(imported != NULL);
    ASSERT_EQ(3, imported->getXSize());
    ASSERT_EQ(2, imported->getYSize());
    EXPECT_TRUE(hasRgb(imported, 0, 0, 0, 255, 7));
    EXPECT_TRUE(hasRgb(imported, 1, 0, 10, 254, 7));
    EXPECT_TRUE(hasRgb(imported, 2, 0, 20, 253, 7));
    EXPECT_TRUE(hasRgb(imported, 0, 1, 30, 252, 7));
    EXPECT_TRUE(hasRgb(imported, 1, 1, 40, 251, 7));
    EXPECT_TRUE(hasRgb(imported, 2, 1, 40, 251, 7));
    delete imported;
}

TEST(ImagePersistenceTest, given_grayPalettes_when_exportingPng8bitIndexed_then_keepsUpTo256Colors)
{
    // 1. Arrange
    // Without a palette, the image has the 256 gray levels; the other one has 300 colors
    if ( !ImagePersistence::isPngExportAvailable() ) {
        return;
    }
    IndexedColorImageUncompressed gray;
    RGBColorPalette *large = new RGBColorPalette();
    large->init(300);
    IndexedColorImageUncompressed image(large);
    int i;
    gray.init(1, 1);
    image.init(1, 1);

    for ( i = 0; i < 2; i++ ) {
        ByteArrayOutputStream os;

        // Action
        const BOOLEAN exported = ImagePersistence::exportPNG_8bitIndexed(os, i == 0 ? &gray : &image);

        // Assert
        ASSERT_TRUE(exported);
        ASSERT_TRUE(os.size() > 41);
        const unsigned char *bytes = os.toByteArray();
        EXPECT_EQ(3, (int)bytes[25]);
        EXPECT_EQ(768, bytes[35] * 256 + bytes[36]);
    }
}

TEST(ImagePersistenceTest, given_noPixelsOrColors_when_exportingPng8bitIndexed_then_writesNothing)
{
    // 1. Arrange
    IndexedColorImageUncompressed withoutPixels;
    RGBColorPalette *empty = new RGBColorPalette();
    empty->init(0);
    IndexedColorImageUncompressed withoutColors(empty);
    withoutColors.init(1, 1);
    ByteArrayOutputStream os;

    // Action and assert
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, NULL));
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, &withoutPixels));
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, &withoutColors));
    EXPECT_EQ(0, (int)os.size());
}

VITRAL_TEST_MAIN()
