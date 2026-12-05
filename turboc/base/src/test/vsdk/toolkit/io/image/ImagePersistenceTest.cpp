#include <stdio.h>
#include <string.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/io/File.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"

// Images read from PPM and DDS files, with 8.3 names in the folder of the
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
