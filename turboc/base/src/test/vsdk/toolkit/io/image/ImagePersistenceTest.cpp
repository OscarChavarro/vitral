#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/File.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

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
    const BOOLEAN equal = ((p->r & 0xff) == r && (p->g & 0xff) == g &&
        (p->b & 0xff) == b) ? TRUE : FALSE;
    delete p;
    return equal;
}

// True when the pixel has the components
static BOOLEAN
hasRgba(RGBAImageUncompressed *image, int x, int y, int r, int g, int b, int a)
{
    RGBAPixel p;
    image->getPixelRgba(x, y, &p);
    return ((p.r & 0xff) == r && (p.g & 0xff) == g && (p.b & 0xff) == b &&
        (p.a & 0xff) == a) ? TRUE : FALSE;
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
    EXPECT_EQ(7, compressed->getRawImage()[0]);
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

VITRAL_TEST_MAIN()
