#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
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
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

/**
The readers of images from any source of bytes: here, from the memory.
*/

typedef std::vector<unsigned char> Bytes;

static std::unique_ptr<PersistenceElement> openBytes(Bytes &bytes)
{
    return std::unique_ptr<PersistenceElement>(
        FilePersistenceElement::ofBytes(bytes.data(), static_cast<int>(bytes.size())));
}

static void addNumber(Bytes &bytes, unsigned int number, int count)
{
    for ( int i = 0; i < count; i++ ) {
        bytes.push_back(static_cast<unsigned char>(number >> (8 * i) & 0xffu));
    }
}

static Bytes pixelsOf(const Image &image)
{
    const unsigned char *bytes = reinterpret_cast<const unsigned char *>(image.getRawImageDirectBuffer());
    return Bytes(bytes, bytes + image.getXSize() * image.getYSize() * image.getBytesPerPixel());
}

static Bytes createTarga(int type, int width, int height, int depth, int descriptor, const Bytes &data)
{
    Bytes bytes(18, 0);
    bytes[2] = static_cast<unsigned char>(type);
    bytes[12] = static_cast<unsigned char>(width);
    bytes[14] = static_cast<unsigned char>(height);
    bytes[16] = static_cast<unsigned char>(depth);
    bytes[17] = static_cast<unsigned char>(descriptor);
    for ( const unsigned char byte : data ) {
        bytes.push_back(byte);
    }
    return bytes;
}

static std::unique_ptr<Image> readTarga(Bytes bytes)
{
    const std::unique_ptr<PersistenceElement> element = openBytes(bytes);
    ImagePersistenceTarga reader;
    return std::unique_ptr<Image>(reader.importImage(*element, "test.tga"));
}

TEST(ImageReadersTest, given_targaOfColors_when_imported_then_theRedIsFirstAndTheBottomRowToo) {
    // Arrange: from the bottom, blue first
    const Bytes file = createTarga(2, 1, 2, 24, 0, {3, 2, 1, 6, 5, 4});
    const Bytes fromTop = createTarga(2, 1, 2, 24, 0x20, {6, 5, 4, 3, 2, 1});

    // Action
    const std::unique_ptr<Image> image = readTarga(file);
    const std::unique_ptr<Image> other = readTarga(fromTop);

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, other);
    EXPECT_EQ(3, image->getBytesPerPixel());
    EXPECT_EQ((Bytes{1, 2, 3, 4, 5, 6}), pixelsOf(*image));
    EXPECT_EQ(pixelsOf(*image), pixelsOf(*other));
}

TEST(ImageReadersTest, given_grayTargas_when_imported_then_theyKeepTheirChannels) {
    // Action
    const std::unique_ptr<Image> gray = readTarga(createTarga(3, 1, 2, 8, 0, {7, 9}));
    const std::unique_ptr<Image> grayAlpha = readTarga(createTarga(3, 1, 2, 16, 8, {7, 8, 9, 10}));

    // Assert
    ASSERT_NE(nullptr, gray);
    EXPECT_EQ(1, gray->getBytesPerPixel());
    // The gray images begin with the top row
    EXPECT_EQ((Bytes{9, 7}), pixelsOf(*gray));
    ASSERT_NE(nullptr, grayAlpha);
    EXPECT_EQ(2, grayAlpha->getBytesPerPixel());
    EXPECT_EQ((Bytes{7, 8, 9, 10}), pixelsOf(*grayAlpha));
}

TEST(ImageReadersTest, given_runsInATarga_when_imported_then_theyAreRepeated) {
    // Arrange: three equal pixels, and one alone
    const Bytes data = {0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40};

    // Action
    const std::unique_ptr<Image> image = readTarga(createTarga(10, 4, 1, 32, 8, data));

    // Assert
    ASSERT_NE(nullptr, image);
    EXPECT_EQ((Bytes{1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 10, 20, 30, 40}), pixelsOf(*image));
}

TEST(ImageReadersTest, given_aTargaCutShort_when_imported_then_thereIsNoImage) {
    const Bytes plain = createTarga(2, 2, 2, 24, 0, Bytes(12, 5));
    const Bytes runs = createTarga(10, 4, 1, 32, 8, {0x82, 3, 2, 1, 4, 0x00, 30, 20, 10, 40});
    for ( size_t length = 0; length < plain.size(); length++ ) {
        EXPECT_EQ(nullptr, readTarga(Bytes(plain.begin(), plain.begin() + static_cast<long>(length)))) << length;
    }
    for ( size_t length = 0; length < runs.size(); length++ ) {
        EXPECT_EQ(nullptr, readTarga(Bytes(runs.begin(), runs.begin() + static_cast<long>(length)))) << length;
    }
}

TEST(ImageReadersTest, given_aRunBeyondTheEndOfATarga_when_imported_then_theRestIsNotUsed) {
    // Action
    const std::unique_ptr<Image> image = readTarga(createTarga(10, 1, 1, 24, 0, {0x85, 3, 2, 1}));

    // Assert
    ASSERT_NE(nullptr, image);
    EXPECT_EQ((Bytes{1, 2, 3}), pixelsOf(*image));
}

TEST(ImageReadersTest, given_rawBytes_when_imported_then_theFirstRowIsTheTop) {
    // Arrange
    Bytes bytes = {1, 2, 3, 4, 5, 6};

    // Action
    const std::unique_ptr<Image> colors(ImagePersistenceRaw::importImage(*openBytes(bytes), "test.raw", 1, 2, 3));
    const std::unique_ptr<Image> gray(ImagePersistenceRaw::importImage(*openBytes(bytes), "test.raw", 2, 3, 1));
    const std::unique_ptr<Image> wrong(ImagePersistenceRaw::importImage(*openBytes(bytes), "test.raw", 2, 2, 1));

    // Assert
    ASSERT_NE(nullptr, colors);
    EXPECT_EQ((Bytes{4, 5, 6, 1, 2, 3}), pixelsOf(*colors));
    ASSERT_NE(nullptr, gray);
    EXPECT_EQ(bytes, pixelsOf(*gray));
    EXPECT_EQ(nullptr, wrong);
}

static Bytes createDds(int width, int height, int levelCount, const char *code, size_t dataSize)
{
    Bytes bytes = {'D', 'D', 'S', ' '};
    addNumber(bytes, 124, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, static_cast<unsigned int>(height), 4);
    addNumber(bytes, static_cast<unsigned int>(width), 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, static_cast<unsigned int>(levelCount), 4);
    bytes.resize(76, 0);
    addNumber(bytes, 32, 4);
    addNumber(bytes, 4, 4);
    for ( int i = 0; i < 4; i++ ) {
        bytes.push_back(static_cast<unsigned char>(code[i]));
    }
    bytes.resize(128, 0);
    for ( size_t i = 0; i < dataSize; i++ ) {
        bytes.push_back(static_cast<unsigned char>(i));
    }
    return bytes;
}

static void deleteAll(java::ArrayList<RGBAImageCompressed *> &levels)
{
    for ( long i = 0; i < levels.size(); i++ ) {
        delete levels.get(i);
    }
    levels.clear();
}

TEST(ImageReadersTest, given_aCompressedDdsWithLevels_when_imported_then_allOfThemAreThere) {
    // Arrange: 8 x 4, 4 x 2, 2 x 1 and 1 x 1: 2, 1, 1 and 1 blocks
    Bytes bytes = createDds(8, 4, 4, "DXT1", 40);

    // Action
    java::ArrayList<RGBAImageCompressed *> levels =
        ImagePersistenceDds::importLevels(openBytes(bytes).release(), "test.dds");

    // Assert
    ASSERT_EQ(4, levels.size());
    const int sides[4][3] = {{8, 4, 16}, {4, 2, 8}, {2, 1, 8}, {1, 1, 8}};
    int first = 0;
    for ( int i = 0; i < 4; i++ ) {
        EXPECT_EQ(sides[i][0], levels.get(i)->getXSize());
        EXPECT_EQ(sides[i][1], levels.get(i)->getYSize());
        EXPECT_EQ(sides[i][2], levels.get(i)->getCompressedDataSize());
        EXPECT_EQ(RGBAImageCompressed::COMPRESSION_DXT1 + 0, levels.get(i)->getCompressionFormat());
        EXPECT_EQ(first, levels.get(i)->getRawImageDirectBuffer()[0]);
        first += sides[i][2];
    }
    deleteAll(levels);
}

TEST(ImageReadersTest, given_aDdsCutShortOrOfFloats_when_levelsAreImported_then_thereAreNone) {
    // Arrange
    Bytes whole = createDds(8, 4, 4, "DXT5", 80);
    Bytes cut(whole.begin(), whole.end() - 1);
    const char oneFloat[4] = {114, 0, 0, 0};
    Bytes floats = createDds(2, 2, 1, oneFloat, 16);

    // Action
    java::ArrayList<RGBAImageCompressed *> all =
        ImagePersistenceDds::importLevels(openBytes(whole).release(), "whole.dds");
    java::ArrayList<RGBAImageCompressed *> some =
        ImagePersistenceDds::importLevels(openBytes(cut).release(), "cut.dds");
    java::ArrayList<RGBAImageCompressed *> none =
        ImagePersistenceDds::importLevels(openBytes(floats).release(), "floats.dds");

    // Assert
    EXPECT_EQ(4, all.size());
    EXPECT_TRUE(some.isEmpty());
    EXPECT_TRUE(none.isEmpty());
    deleteAll(all);
}

TEST(ImageReadersTest, given_aDdsOfFloats_when_readByLevels_then_itsBytesAreGiven) {
    // Arrange
    const char oneFloat[4] = {114, 0, 0, 0};
    Bytes bytes = createDds(2, 2, 1, oneFloat, 16);
    ImagePersistenceDds reader;
    java::ArrayList<unsigned char> level;

    // Action
    const bool opened = reader.open(openBytes(bytes).release(), "floats.dds");
    const bool read = opened && reader.readLevel(level);

    // Assert
    ASSERT_TRUE(read);
    EXPECT_EQ(ImagePersistenceDds::FLOATS, reader.getFormat());
    EXPECT_FALSE(reader.isCompressed());
    ASSERT_EQ(16, level.size());
    EXPECT_EQ(15, level.get(15));
    EXPECT_FALSE(reader.readLevel(level));
}

static const int EXR_WIDTH = 3;
static const int EXR_HEIGHT = 2;

static void addText(Bytes &bytes, const std::string &text)
{
    bytes.insert(bytes.end(), text.begin(), text.end());
    bytes.push_back(0);
}

static void addAttribute(Bytes &bytes, const char *name, const char *kind, unsigned int length)
{
    addText(bytes, name);
    addText(bytes, kind);
    addNumber(bytes, length, 4);
}

static unsigned short exrValue(int x, int y, int channel)
{
    return static_cast<unsigned short>(100 * channel + 10 * y + x);
}

/// A picture without compression, whose channels are in the order of their names
static Bytes createExr()
{
    Bytes bytes;
    addNumber(bytes, 0x01312f76u, 4);
    addNumber(bytes, 2, 4);
    addAttribute(bytes, "channels", "chlist", 3 * 18 + 1);
    for ( const char *name : {"B", "G", "R"} ) {
        addText(bytes, name);
        addNumber(bytes, 1, 4);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 1, 4);
        addNumber(bytes, 1, 4);
    }
    addNumber(bytes, 0, 1);
    addAttribute(bytes, "compression", "compression", 1);
    addNumber(bytes, 0, 1);
    addAttribute(bytes, "dataWindow", "box2i", 16);
    addNumber(bytes, 0, 4);
    addNumber(bytes, 0, 4);
    addNumber(bytes, EXR_WIDTH - 1, 4);
    addNumber(bytes, EXR_HEIGHT - 1, 4);
    addAttribute(bytes, "lineOrder", "lineOrder", 1);
    addNumber(bytes, 0, 1);
    addNumber(bytes, 0, 1);
    const unsigned int blockLength = 8u + 6u * EXR_WIDTH;
    const unsigned int start = static_cast<unsigned int>(bytes.size()) + 8u * EXR_HEIGHT;
    for ( unsigned int y = 0; y < EXR_HEIGHT; y++ ) {
        addNumber(bytes, start + y * blockLength, 4);
        addNumber(bytes, 0, 4);
    }
    for ( int y = 0; y < EXR_HEIGHT; y++ ) {
        addNumber(bytes, static_cast<unsigned int>(y), 4);
        addNumber(bytes, 6u * EXR_WIDTH, 4);
        for ( int channel = 2; channel >= 0; channel-- ) {
            for ( int x = 0; x < EXR_WIDTH; x++ ) {
                addNumber(bytes, exrValue(x, y, channel), 2);
            }
        }
    }
    return bytes;
}

static std::unique_ptr<RGBAImageHDRUncompressed> readExr(Bytes bytes)
{
    return std::unique_ptr<RGBAImageHDRUncompressed>(
        ImagePersistenceExr::importRGBAHDR(*openBytes(bytes), "test.exr"));
}

TEST(ImageReadersTest, given_anExr_when_imported_then_itsHalfFloatsAreInTheirPlaces) {
    // Action
    const std::unique_ptr<RGBAImageHDRUncompressed> image = readExr(createExr());

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_EQ(EXR_WIDTH, image->getXSize());
    ASSERT_EQ(EXR_HEIGHT, image->getYSize());
    for ( int y = 0; y < EXR_HEIGHT; y++ ) {
        for ( int x = 0; x < EXR_WIDTH; x++ ) {
            RGBAPixelHDR pixel;
            image->getPixel(x, y, &pixel);
            EXPECT_EQ(exrValue(x, y, 0), pixel.getR());
            EXPECT_EQ(exrValue(x, y, 1), pixel.getG());
            EXPECT_EQ(exrValue(x, y, 2), pixel.getB());
            EXPECT_EQ(HalfFloatMipmaps::ONE + 0, pixel.getA());
        }
    }
}

TEST(ImageReadersTest, given_aDamagedExr_when_imported_then_nothingIsReadOutOfPlace) {
    const Bytes whole = createExr();
    for ( size_t length = 1; length < whole.size(); length++ ) {
        EXPECT_EQ(nullptr, readExr(Bytes(whole.begin(), whole.begin() + static_cast<long>(length)))) << length;
    }
    // Whatever comes out of these ones
    for ( size_t i = 0; i < whole.size(); i++ ) {
        Bytes damaged = whole;
        damaged[i] = 0xff;
        readExr(damaged);
    }
}
