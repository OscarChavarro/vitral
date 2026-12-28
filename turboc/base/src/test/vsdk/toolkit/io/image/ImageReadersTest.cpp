#include "vsdk/toolkit/VitralTest.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/image/ImagePersistenceRaw.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/io/image/dds/ImagePersistenceDds.h"
#include "vsdk/toolkit/io/image/exr/ImagePersistenceExr.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

// The readers of images from any source of bytes: here, from the memory.

enum { EXR_WIDTH = 3, EXR_HEIGHT = 2, FILE_LIMIT = 512 };

/// The bytes of a file, that grows at its end
class TestBytes {
  private:
    unsigned char data[FILE_LIMIT];
    int size;

  public:
    TestBytes() : size(0) { memset(data, 0, sizeof(data)); }
    int getSize() const { return size; }
    void setSize(int newSize) { size = newSize; }
    void set(int place, unsigned char value) { data[place] = value; }
    /// BORROW (return): array of this object; never deleted by the caller.
    const unsigned char *getData() const { return data; }

    void addNumber(unsigned long number, int count)
    {
        for ( int i = 0; i < count; i++ ) {
            data[size++] = (unsigned char)(number >> (8 * i) & 0xffUL);
        }
    }

    void addText(const char *text)
    {
        for ( int i = 0; text[i] != '\0'; i++ ) {
            data[size++] = (unsigned char)text[i];
        }
        data[size++] = 0;
    }

    void addAttribute(const char *name, const char *kind, int length)
    {
        addText(name);
        addText(kind);
        addNumber((unsigned long)length, 4);
    }
};

/// OWN (return): new object; the caller deletes it.
static FilePersistenceElement *
openBytes(const TestBytes &bytes, int length)
{
    return FilePersistenceElement::ofBytes(bytes.getData(), length);
}

static void
createTarga(TestBytes &bytes, int type, int width, int height, int depth, int descriptor,
    const unsigned char *data, int length)
{
    bytes.setSize(18 + length);
    bytes.set(2, (unsigned char)type);
    bytes.set(12, (unsigned char)width);
    bytes.set(14, (unsigned char)height);
    bytes.set(16, (unsigned char)depth);
    bytes.set(17, (unsigned char)descriptor);
    for ( int i = 0; i < length; i++ ) {
        bytes.set(18 + i, data[i]);
    }
}

/// OWN (return): new object, or null; the caller deletes it.
static Image *
readTarga(const TestBytes &bytes, int length)
{
    /// OWN: deleted in this function.
    FilePersistenceElement *element = openBytes(bytes, length);
    ImagePersistenceTarga targa;
    Image *image = targa.importImage(*element, "test.tga");
    delete element;
    return image;
}

/// OWN (return): new object, or null; the caller deletes it.
static Image *
readRaw(const TestBytes &bytes, int width, int height, int bytesPerPixel)
{
    /// OWN: deleted in this function.
    FilePersistenceElement *element = openBytes(bytes, bytes.getSize());
    Image *image = ImagePersistenceRaw::importImage(*element, "test.raw", width, height, bytesPerPixel);
    delete element;
    return image;
}

static BOOLEAN
hasBytes(const Image *image, const unsigned char *bytes, int count)
{
    return image != NULL && image->getXSize() * image->getYSize() * image->getBytesPerPixel() == count &&
        memcmp(image->getRawImageDirectBuffer(), bytes, count) == 0 ? TRUE : FALSE;
}

TEST(ImageReadersTest, given_targaOfColors_when_imported_then_theRedIsFirstAndTheBottomRowToo)
{
    // 1. Arrange: from the bottom, blue first
    const unsigned char data[] = {3, 2, 1, 6, 5, 4};
    const unsigned char dataFromTop[] = {6, 5, 4, 3, 2, 1};
    const unsigned char expected[] = {1, 2, 3, 4, 5, 6};
    TestBytes file;
    TestBytes fromTop;
    createTarga(file, 2, 1, 2, 24, 0, data, 6);
    createTarga(fromTop, 2, 1, 2, 24, 0x20, dataFromTop, 6);

    // Action
    /// OWN: deleted at the end of the test.
    Image *image = readTarga(file, file.getSize());
    /// OWN: deleted at the end of the test.
    Image *other = readTarga(fromTop, fromTop.getSize());

    // Assert
    ASSERT_TRUE(image != NULL && other != NULL);
    EXPECT_EQ(3, image->getBytesPerPixel());
    EXPECT_TRUE(hasBytes(image, expected, 6));
    EXPECT_TRUE(hasBytes(other, expected, 6));
    delete other;
    delete image;
}

TEST(ImageReadersTest, given_grayTargas_when_imported_then_theyKeepTheirChannels)
{
    // 1. Arrange
    const unsigned char grayData[] = {7, 9};
    const unsigned char grayAlphaData[] = {7, 8, 9, 10};
    // The gray images begin with the top row
    const unsigned char expected[] = {9, 7};
    TestBytes grayFile;
    TestBytes grayAlphaFile;
    createTarga(grayFile, 3, 1, 2, 8, 0, grayData, 2);
    createTarga(grayAlphaFile, 3, 1, 2, 16, 8, grayAlphaData, 4);

    // Action
    /// OWN: deleted at the end of the test.
    Image *gray = readTarga(grayFile, grayFile.getSize());
    /// OWN: deleted at the end of the test.
    Image *grayAlpha = readTarga(grayAlphaFile, grayAlphaFile.getSize());

    // Assert
    ASSERT_TRUE(gray != NULL && grayAlpha != NULL);
    EXPECT_EQ(1, gray->getBytesPerPixel());
    EXPECT_TRUE(hasBytes(gray, expected, 2));
    EXPECT_EQ(2, grayAlpha->getBytesPerPixel());
    EXPECT_TRUE(hasBytes(grayAlpha, grayAlphaData, 4));
    delete grayAlpha;
    delete gray;
}

TEST(ImageReadersTest, given_runsInATarga_when_imported_then_theyAreRepeated)
{
    // 1. Arrange: three equal pixels, and one alone
    const unsigned char data[] = {0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40};
    const unsigned char expected[] = {1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 10, 20, 30, 40};
    TestBytes file;
    createTarga(file, 10, 4, 1, 32, 8, data, 10);

    // Action
    /// OWN: deleted at the end of the test.
    Image *image = readTarga(file, file.getSize());

    // Assert
    EXPECT_TRUE(hasBytes(image, expected, 16));
    delete image;
}

TEST(ImageReadersTest, given_aTargaCutShort_when_imported_then_thereIsNoImage)
{
    const unsigned char fives[] = {5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5};
    const unsigned char runData[] = {0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40};
    TestBytes files[2];
    createTarga(files[0], 2, 2, 2, 24, 0, fives, 12);
    createTarga(files[1], 10, 4, 1, 32, 8, runData, 10);
    for ( int i = 0; i < 2; i++ ) {
        for ( int length = 0; length < files[i].getSize(); length++ ) {
            /// OWN: deleted here.
            Image *image = readTarga(files[i], length);
            EXPECT_TRUE(image == NULL);
            delete image;
        }
    }
}

TEST(ImageReadersTest, given_aRunBeyondTheEndOfATarga_when_imported_then_theRestIsNotUsed)
{
    // 1. Arrange
    const unsigned char data[] = {0x85, 3, 2, 1};
    const unsigned char expected[] = {1, 2, 3};
    TestBytes file;
    createTarga(file, 10, 1, 1, 24, 0, data, 4);

    // Action
    /// OWN: deleted at the end of the test.
    Image *image = readTarga(file, file.getSize());

    // Assert
    EXPECT_TRUE(hasBytes(image, expected, 3));
    delete image;
}

TEST(ImageReadersTest, given_rawBytes_when_imported_then_theFirstRowIsTheTop)
{
    // 1. Arrange
    const unsigned char expectedColors[] = {4, 5, 6, 1, 2, 3};
    const unsigned char expectedGray[] = {1, 2, 3, 4, 5, 6};
    TestBytes bytes;
    for ( int i = 1; i <= 6; i++ ) {
        bytes.addNumber(i, 1);
    }

    // Action
    /// OWN: deleted at the end of the test.
    Image *colors = readRaw(bytes, 1, 2, 3);
    /// OWN: deleted at the end of the test.
    Image *gray = readRaw(bytes, 2, 3, 1);
    /// OWN: deleted at the end of the test.
    Image *wrong = readRaw(bytes, 2, 2, 1);

    // Assert
    EXPECT_TRUE(hasBytes(colors, expectedColors, 6));
    EXPECT_TRUE(hasBytes(gray, expectedGray, 6));
    EXPECT_TRUE(wrong == NULL);
    delete wrong;
    delete gray;
    delete colors;
}

/// `code`: four bytes
static void
createDds(TestBytes &bytes, int width, int height, int levelCount, const char *code, int dataSize)
{
    const char signature[] = "DDS ";
    int i;
    for ( i = 0; i < 4; i++ ) {
        bytes.addNumber((unsigned char)signature[i], 1);
    }
    bytes.addNumber(124, 4);
    bytes.addNumber(0, 4);
    bytes.addNumber(height, 4);
    bytes.addNumber(width, 4);
    bytes.addNumber(0, 4);
    bytes.addNumber(0, 4);
    bytes.addNumber(levelCount, 4);
    bytes.setSize(76);
    bytes.addNumber(32, 4);
    bytes.addNumber(4, 4);
    for ( i = 0; i < 4; i++ ) {
        bytes.addNumber((unsigned char)code[i], 1);
    }
    bytes.setSize(128);
    for ( i = 0; i < dataSize; i++ ) {
        bytes.addNumber(i, 1);
    }
}

static void
deleteLevels(ArrayList<RGBAImageCompressed *> &levels)
{
    for ( long int i = 0; i < levels.size(); i++ ) {
        delete levels.get(i);
    }
    levels.clear();
}

TEST(ImageReadersTest, given_aCompressedDdsWithLevels_when_imported_then_allOfThemAreThere)
{
    // 1. Arrange: 8 x 4, 4 x 2, 2 x 1 and 1 x 1: 2, 1, 1 and 1 blocks
    TestBytes bytes;
    createDds(bytes, 8, 4, 4, "DXT1", 40);

    // Action
    /// OWN: the elements are deleted at the end of the test.
    ArrayList<RGBAImageCompressed *> levels =
        ImagePersistenceDds::importLevels(openBytes(bytes, bytes.getSize()), "test.dds");

    // Assert
    ASSERT_EQ(4, levels.size());
    const int sides[4][3] = {{8, 4, 16}, {4, 2, 8}, {2, 1, 8}, {1, 1, 8}};
    int first = 0;
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(sides[i][0], levels.get(i)->getXSize());
        EXPECT_EQ(sides[i][1], levels.get(i)->getYSize());
        EXPECT_EQ(sides[i][2], levels.get(i)->getCompressedDataSize());
        EXPECT_EQ((int)RGBAImageCompressed::COMPRESSION_DXT1, levels.get(i)->getCompressionFormat());
        EXPECT_EQ(first, levels.get(i)->getRawImageDirectBuffer()[0]);
        first += sides[i][2];
    }
    deleteLevels(levels);
}

TEST(ImageReadersTest, given_aDdsCutShortOrOfFloats_when_levelsAreImported_then_thereAreNone)
{
    // 1. Arrange
    const char floatCode[] = {114, 0, 0, 0};
    TestBytes whole;
    TestBytes floats;
    createDds(whole, 8, 4, 4, "DXT5", 80);
    createDds(floats, 2, 2, 1, floatCode, 16);

    // Action
    /// OWN: the elements are deleted at the end of the test.
    ArrayList<RGBAImageCompressed *> all =
        ImagePersistenceDds::importLevels(openBytes(whole, whole.getSize()), "whole.dds");
    ArrayList<RGBAImageCompressed *> some =
        ImagePersistenceDds::importLevels(openBytes(whole, whole.getSize() - 1), "cut.dds");
    ArrayList<RGBAImageCompressed *> none =
        ImagePersistenceDds::importLevels(openBytes(floats, floats.getSize()), "floats.dds");

    // Assert
    EXPECT_EQ(4, all.size());
    EXPECT_EQ(0, some.size());
    EXPECT_EQ(0, none.size());
    deleteLevels(all);
}

TEST(ImageReadersTest, given_aDdsOfFloats_when_readByLevels_then_itsBytesAreGiven)
{
    // 1. Arrange
    const char floatCode[] = {114, 0, 0, 0};
    TestBytes bytes;
    createDds(bytes, 2, 2, 1, floatCode, 16);
    ImagePersistenceDds reader;

    // Action
    const BOOLEAN opened = reader.open(openBytes(bytes, bytes.getSize()), "floats.dds");
    ArrayList<unsigned char> level;
    const BOOLEAN given = reader.readLevel(level);

    // Assert
    ASSERT_TRUE(opened && given);
    EXPECT_EQ((int)ImagePersistenceDds::FLOATS, (int)reader.getFormat());
    EXPECT_FALSE(reader.isCompressed());
    ASSERT_EQ(16, level.size());
    EXPECT_EQ(15, level.get(15));
    EXPECT_FALSE(reader.readLevel(level));
}

static int
exrValue(int x, int y, int channel)
{
    return 100 * channel + 10 * y + x;
}

/// A picture without compression, whose channels are in the order of their names
static void
createExr(TestBytes &bytes)
{
    const char *names[] = {"B", "G", "R"};
    int i;
    int y;
    bytes.addNumber(0x01312f76UL, 4);
    bytes.addNumber(2, 4);
    bytes.addAttribute("channels", "chlist", 3 * 18 + 1);
    for ( i = 0; i < 3; i++ ) {
        bytes.addText(names[i]);
        bytes.addNumber(1, 4);
        bytes.addNumber(0, 4);
        bytes.addNumber(1, 4);
        bytes.addNumber(1, 4);
    }
    bytes.addNumber(0, 1);
    bytes.addAttribute("compression", "compression", 1);
    bytes.addNumber(0, 1);
    bytes.addAttribute("dataWindow", "box2i", 16);
    bytes.addNumber(0, 4);
    bytes.addNumber(0, 4);
    bytes.addNumber(EXR_WIDTH - 1, 4);
    bytes.addNumber(EXR_HEIGHT - 1, 4);
    bytes.addAttribute("lineOrder", "lineOrder", 1);
    bytes.addNumber(0, 1);
    bytes.addNumber(0, 1);
    const int blockLength = 8 + 6 * EXR_WIDTH;
    const int start = bytes.getSize() + 8 * EXR_HEIGHT;
    for ( y = 0; y < EXR_HEIGHT; y++ ) {
        bytes.addNumber(start + y * blockLength, 4);
        bytes.addNumber(0, 4);
    }
    for ( y = 0; y < EXR_HEIGHT; y++ ) {
        bytes.addNumber(y, 4);
        bytes.addNumber(6 * EXR_WIDTH, 4);
        for ( int channel = 2; channel >= 0; channel-- ) {
            for ( int x = 0; x < EXR_WIDTH; x++ ) {
                bytes.addNumber(exrValue(x, y, channel), 2);
            }
        }
    }
}

/// OWN (return): new object, or null; the caller deletes it.
static RGBAImageHDRUncompressed *
readExr(const TestBytes &bytes, int length)
{
    /// OWN: deleted in this function.
    FilePersistenceElement *element = openBytes(bytes, length);
    RGBAImageHDRUncompressed *image = ImagePersistenceExr::importRGBAHDR(*element, "test.exr");
    delete element;
    return image;
}

TEST(ImageReadersTest, given_anExr_when_imported_then_itsHalfFloatsAreInTheirPlaces)
{
    // 1. Arrange
    TestBytes bytes;
    createExr(bytes);

    // Action
    /// OWN: deleted at the end of the test.
    RGBAImageHDRUncompressed *image = readExr(bytes, bytes.getSize());

    // Assert
    ASSERT_TRUE(image != NULL);
    ASSERT_EQ((int)EXR_WIDTH, image->getXSize());
    ASSERT_EQ((int)EXR_HEIGHT, image->getYSize());
    for ( int y = 0; y < EXR_HEIGHT; y++ ) {
        for ( int x = 0; x < EXR_WIDTH; x++ ) {
            RGBAPixelHDR pixel;
            image->getPixel(x, y, &pixel);
            EXPECT_EQ(exrValue(x, y, 0), (int)pixel.getR());
            EXPECT_EQ(exrValue(x, y, 1), (int)pixel.getG());
            EXPECT_EQ(exrValue(x, y, 2), (int)pixel.getB());
            EXPECT_EQ((int)HalfFloatMipmaps::ONE, (int)pixel.getA());
        }
    }
    delete image;
}

TEST(ImageReadersTest, given_aDamagedExr_when_imported_then_nothingIsReadOutOfPlace)
{
    TestBytes whole;
    createExr(whole);
    for ( int length = 1; length < whole.getSize(); length++ ) {
        /// OWN: deleted here.
        RGBAImageHDRUncompressed *cut = readExr(whole, length);
        EXPECT_TRUE(cut == NULL);
        delete cut;
    }
    // Whatever comes out of these ones, but a memory error
    for ( int i = 0; i < whole.getSize(); i++ ) {
        TestBytes damaged(whole);
        damaged.set(i, 0xff);
        delete readExr(damaged, damaged.getSize());
    }
}

VITRAL_TEST_MAIN()
