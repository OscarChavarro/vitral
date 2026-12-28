#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include <unistd.h>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/OutputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/image/ImagePersistenceGif.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBImageFloatUncompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

namespace {

class MemoryOutputStream : public java::OutputStream {
  public:
    std::vector<unsigned char> bytes;

    void write(int value) override { bytes.push_back(static_cast<unsigned char>(value)); }
    void write(const unsigned char *buffer, int offset, int length) override {
        bytes.insert(bytes.end(), buffer + offset, buffer + offset + length);
    }
    void flush() override {}
    void close() override {}
};

java::String headerOf(const std::vector<unsigned char> &bytes, int lines) {
    size_t end = 0;
    for ( int found = 0; end < bytes.size() && found < lines; end++ ) {
        if ( bytes[end] == '\n' ) {
            found++;
        }
    }
    return java::String(std::string(bytes.begin(), bytes.begin() + static_cast<long>(end)).c_str());
}

}

TEST(ImagePersistenceTest, ExportPpmToStreamMatchesExportToFile) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(3, 2);
    image.putPixel(0, 0, (char)255, 0, 0);
    image.putPixel(2, 1, 0, (char)128, (char)200);

    java::String path = java::String(testing::TempDir().c_str()) + "vitral_ppm_stream.ppm";
    java::File file(path.c_str());
    ASSERT_TRUE(ImagePersistence::exportPPM(file, &image));
    std::vector<unsigned char> fileBytes;
    MemoryOutputStream os;
    {
        java::FileInputStream fis(path.c_str());
        for ( int c = fis.read(); c >= 0; c = fis.read() ) {
            fileBytes.push_back(static_cast<unsigned char>(c));
        }
    }
    std::remove(path.c_str());

    // Action
    const bool exported = ImagePersistence::exportPPM(os, &image);

    // Assert
    ASSERT_TRUE(exported);
    EXPECT_EQ(fileBytes, os.bytes);

    // Action
    // Header, then the rows from the top (y = 0)
    const java::String header = headerOf(os.bytes, 4);

    // Assert
    ASSERT_EQ(static_cast<size_t>(header.length()) + 18, os.bytes.size());
    EXPECT_EQ(255, os.bytes[header.length()]);
    EXPECT_EQ(128, os.bytes[header.length() + 9 + 6 + 1]);
    EXPECT_EQ(200, os.bytes[header.length() + 9 + 6 + 2]);
}

TEST(ImagePersistenceTest, ExportPngToStreamMatchesExportToFileAndReadsBack) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(5, 3);
    for ( int y = 0; y < 3; y++ ) {
        for ( int x = 0; x < 5; x++ ) {
            image.putPixel(x, y, (char)(40 * x), (char)(100 * y), (char)(x * y + 7));
        }
    }

    java::String path = java::String(testing::TempDir().c_str()) + "vitral_png_stream.png";
    java::File file(path.c_str());
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    ASSERT_TRUE(ImagePersistence::exportPNG(file, &image));
    std::vector<unsigned char> fileBytes;
    MemoryOutputStream os;
    const unsigned char signature[8] = {137, 'P', 'N', 'G', '\r', '\n', 26, '\n'};
    RGBPixel expected;
    RGBPixel actual;
    {
        java::FileInputStream fis(path.c_str());
        for ( int c = fis.read(); c >= 0; c = fis.read() ) {
            fileBytes.push_back(static_cast<unsigned char>(c));
        }
    }

    // Action
    const bool exported = ImagePersistence::exportPNG(os, &image);

    // Assert
    ASSERT_TRUE(exported);
    EXPECT_EQ(fileBytes, os.bytes);
    ASSERT_GE(os.bytes.size(), 8u);
    EXPECT_EQ(0, std::memcmp(signature, os.bytes.data(), 8));

    // Action
    RGBImageUncompressed *imported = ImagePersistence::importRGB(file);
    std::remove(path.c_str());

    // Assert
    ASSERT_NE(nullptr, imported);
    ASSERT_EQ(5, imported->getXSize());
    ASSERT_EQ(3, imported->getYSize());
    for ( int y = 0; y < 3; y++ ) {
        for ( int x = 0; x < 5; x++ ) {
            image.getPixelRgb(x, y, &expected);
            imported->getPixelRgb(x, y, &actual);
            EXPECT_EQ(expected.getR(), actual.getR()) << "pixel " << x << ", " << y;
            EXPECT_EQ(expected.getG(), actual.getG()) << "pixel " << x << ", " << y;
            EXPECT_EQ(expected.getB(), actual.getB()) << "pixel " << x << ", " << y;
        }
    }
    delete imported;
}

TEST(ImagePersistenceTest, ImportRGBAReadsPngPixelsAsOpaque)
{
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(3, 2);
    image.putPixel(0, 0, (char)255, 0, 0);
    image.putPixel(2, 1, 0, 0, (char)200);
    java::String path = java::String(testing::TempDir().c_str()) + "vitral_import_rgba.png";
    java::File file(path.c_str());
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    ASSERT_TRUE(ImagePersistence::exportPNG(file, &image));
    RGBAPixel pixel;

    // Action
    RGBAImageUncompressed* imported = ImagePersistence::importRGBA(file);
    std::remove(path.c_str());

    // Assert
    ASSERT_NE(nullptr, imported);
    EXPECT_EQ(3, imported->getXSize());
    EXPECT_EQ(2, imported->getYSize());

    // Action
    imported->getPixelRgba(0, 0, &pixel);

    // Assert
    EXPECT_EQ(255, (unsigned char)pixel.getR());
    EXPECT_EQ(0, (unsigned char)pixel.getG());
    EXPECT_EQ(255, (unsigned char)pixel.getA());

    // Action
    imported->getPixelRgba(2, 1, &pixel);

    // Assert
    EXPECT_EQ(200, (unsigned char)pixel.getB());
    EXPECT_EQ(255, (unsigned char)pixel.getA());
    delete imported;
}

namespace {

java::String writtenFile(const char *name, const std::vector<unsigned char> &content) {
    java::String path = java::String(testing::TempDir().c_str()) + name;
    std::FILE *fd = std::fopen(path.c_str(), "wb");
    if ( fd != nullptr ) {
        std::fwrite(content.data(), 1, content.size(), fd);
        std::fclose(fd);
    }
    return path;
}

std::vector<unsigned char> textBytes(const char *text) {
    return std::vector<unsigned char>(text, text + std::strlen(text));
}

std::string rgbOf(RGBImageUncompressed *image, int x, int y) {
    RGBPixel *p = image->getPixelRgb(x, y);
    const std::string text = std::to_string(p->getR() & 0xff) + " " +
        std::to_string(p->getG() & 0xff) + " " + std::to_string(p->getB() & 0xff);
    delete p;
    return text;
}

std::string rgbaOf(RGBAImageUncompressed *image, int x, int y) {
    RGBAPixel p;
    image->getPixelRgba(x, y, &p);
    return std::to_string(p.getR() & 0xff) + " " + std::to_string(p.getG() & 0xff) + " " +
        std::to_string(p.getB() & 0xff) + " " + std::to_string(p.getA() & 0xff);
}

std::vector<unsigned char> concatenated(std::vector<unsigned char> first,
                                        const std::vector<unsigned char> &second) {
    first.insert(first.end(), second.begin(), second.end());
    return first;
}

/// A targa header: no identification text unless given, no color map
std::vector<unsigned char> targaHeader(int idLength, int colorMapType, int type,
                                       int colorMapLength, int width, int height,
                                       int depth, int descriptor) {
    const int values[] = {idLength, colorMapType, type, 0, 0,
        colorMapLength & 0xff, colorMapLength >> 8, 24,
        0, 0, 0, 0, width & 0xff, width >> 8, height & 0xff, height >> 8,
        depth, descriptor};
    std::vector<unsigned char> out;
    for ( int value : values ) {
        out.push_back(static_cast<unsigned char>(value));
    }
    return out;
}

// A DDS header of 4x4 pixels with DXT1 blocks, and 8 bytes of blocks
std::vector<unsigned char> ddsFile() {
    std::vector<unsigned char> data(136, 0);
    std::memcpy(data.data(), "DDS ", 4);
    data[4] = 124;
    data[12] = 4;
    data[16] = 4;
    data[80] = 0x04;
    std::memcpy(data.data() + 84, "DXT1", 4);
    return data;
}

}

TEST(ImagePersistenceTest, given_ppmWithComments_when_importing_then_readsItsRowsFromTheTop) {
    // 1. Arrange
    std::vector<unsigned char> content =
        textBytes("P6\n# made by hand\n  # indented comment\n2 2\n255\n");
    for ( int i = 1; i <= 12; i++ ) {
        content.push_back(static_cast<unsigned char>(i));
    }
    java::String path = writtenFile("vitral_comments.ppm", content);

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));

    // Assert
    // The first row of the file is the top one of the image (y = 0)
    ASSERT_NE(nullptr, image);
    EXPECT_EQ(2, image->getXSize());
    EXPECT_EQ(2, image->getYSize());
    EXPECT_EQ("1 2 3", rgbOf(image, 0, 0));
    EXPECT_EQ("4 5 6", rgbOf(image, 1, 0));
    EXPECT_EQ("7 8 9", rgbOf(image, 0, 1));
    EXPECT_EQ("10 11 12", rgbOf(image, 1, 1));
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_filesThatAreNotImages_when_importing_then_givesEmptyImages) {
    // 1. Arrange
    java::String path = writtenFile("vitral_plain.ppm", textBytes("P3\n1 1\n255\n0 0 0\n"));

    // Action
    // Java throws ImageNotRecognizedException; here the image is empty
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    EXPECT_EQ(0, image->getXSize());
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_uncompressedTarga_when_importing_then_skipsItsTextAndColorMap) {
    // 1. Arrange
    // 24 bits, rows from the bottom, an identification text of 2 bytes
    // and a color map of 2 entries of 3 bytes that is not used
    std::vector<unsigned char> header = targaHeader(2, 1, 2, 2, 2, 2, 24, 0);
    java::String path = writtenFile("vitral_rgb.tga", concatenated(header, {
        'i', 'd', 9, 9, 9, 9, 9, 9,
        3, 2, 1, 6, 5, 4,
        9, 8, 7, 12, 11, 10}));

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
    RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgba);
    EXPECT_EQ("1 2 3", rgbOf(image, 0, 1));
    EXPECT_EQ("4 5 6", rgbOf(image, 1, 1));
    EXPECT_EQ("7 8 9", rgbOf(image, 0, 0));
    EXPECT_EQ("10 11 12", rgbOf(image, 1, 0));
    EXPECT_EQ("10 11 12 255", rgbaOf(imageRgba, 1, 0));
    delete image;
    delete imageRgba;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_runLengthTargaFromTheTop_when_importing_then_expandsItsPackets) {
    // 1. Arrange
    // 32 bits, rows from the top: a pixel repeated 3 times and 2 pixels
    std::vector<unsigned char> header = targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28);
    java::String path = writtenFile("vitral_rle.tga", concatenated(header, {
        0x82, 3, 2, 1, 128,
        0x01, 6, 5, 4, 255, 9, 8, 7, 0}));
    ImagePersistenceTarga targa;

    // Action
    RGBAImageUncompressed *image = targa.importRGBA(java::File(path));
    RGBImageUncompressed *imageRgb = targa.importRGB(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgb);
    EXPECT_EQ(5, targa.getXSize());
    EXPECT_EQ(1, targa.getYSize());
    EXPECT_EQ(32, targa.getPixelDepth());
    EXPECT_EQ(20, targa.getTexture().size());
    EXPECT_EQ("1 2 3 128", rgbaOf(image, 0, 0));
    EXPECT_EQ("1 2 3 128", rgbaOf(image, 2, 0));
    EXPECT_EQ("4 5 6 255", rgbaOf(image, 3, 0));
    EXPECT_EQ("7 8 9 0", rgbaOf(image, 4, 0));
    EXPECT_EQ("7 8 9", rgbOf(imageRgb, 4, 0));
    delete image;
    delete imageRgb;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_unsupportedOrTruncatedTargas_when_importing_then_givesNoImage) {
    // 1. Arrange
    // Java throws ImageNotRecognizedException; here the image is null
    java::String paths[] = {
        writtenFile("vitral_mapped.tga", targaHeader(0, 1, 1, 0, 1, 1, 8, 0)),
        writtenFile("vitral_mappedrle.tga", targaHeader(0, 1, 9, 0, 1, 1, 8, 0)),
        writtenFile("vitral_gray.tga", targaHeader(0, 0, 3, 0, 1, 1, 8, 0)),
        writtenFile("vitral_grayrle.tga", targaHeader(0, 0, 11, 0, 1, 1, 8, 0)),
        writtenFile("vitral_unknown.tga", targaHeader(0, 0, 5, 0, 1, 1, 24, 0)),
        writtenFile("vitral_depth.tga", targaHeader(0, 0, 2, 0, 1, 1, 16, 0)),
        writtenFile("vitral_short.tga", concatenated(targaHeader(0, 0, 2, 0, 2, 2, 24, 0), {1, 2, 3})),
        writtenFile("vitral_shortrle.tga", concatenated(targaHeader(0, 0, 10, 0, 2, 2, 24, 0), {0x81, 1, 2, 3})),
        writtenFile("vitral_header.tga", {0, 0, 2})};
    ImagePersistenceTarga targa;

    for ( const java::String &path : paths ) {
        // Action
        RGBImageUncompressed *image = targa.importRGB(java::File(path));

        // Assert
        EXPECT_EQ(nullptr, image) << path.c_str();
        delete image;
        std::remove(path.c_str());
    }
}

TEST(ImagePersistenceTest, given_ddsFiles_when_importing_then_keepsTheirCompressedBlocks) {
    // 1. Arrange
    std::vector<unsigned char> content = ddsFile();
    content[16] = 8;
    content[87] = '5';
    content.resize(128 + 32, 0);
    content[128] = 7;
    java::String path = writtenFile("vitral_image.dds", content);

    // Action
    Image *image = ImagePersistence::importImage(java::File(path));

    // Assert
    RGBAImageCompressed *compressed = dynamic_cast<RGBAImageCompressed *>(image);
    ASSERT_NE(nullptr, compressed);
    EXPECT_EQ(8, compressed->getXSize());
    EXPECT_EQ(4, compressed->getYSize());
    const int dxt5 = RGBAImageCompressed::COMPRESSION_DXT5;
    EXPECT_EQ(dxt5, compressed->getCompressionFormat());
    /// OWN: deleted in this test.
    char *raw = compressed->getRawImage();
    EXPECT_EQ(7, raw[0]);
    delete[] raw;
    delete image;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_wrongDdsFiles_when_importing_then_givesNoImage) {
    // 1. Arrange
    std::vector<std::vector<unsigned char>> files(6, ddsFile());
    files[0].resize(100);
    files[1][3] = 'X';
    files[2][4] = 100;
    files[3][80] = 0x40;
    files[4][87] = '2';
    files[5][16] = 8;
    java::String validPath = writtenFile("vitral_valid.dds", ddsFile());

    // Action
    Image *valid = ImagePersistence::importImage(java::File(validPath));

    // Assert
    RGBAImageCompressed *dxt1 = dynamic_cast<RGBAImageCompressed *>(valid);
    ASSERT_NE(nullptr, dxt1);
    const int expectedFormat = RGBAImageCompressed::COMPRESSION_DXT1;
    EXPECT_EQ(expectedFormat, dxt1->getCompressionFormat());
    delete valid;
    std::remove(validPath.c_str());
    for ( size_t i = 0; i < files.size(); i++ ) {
        // Java throws ImageNotRecognizedException; here there is no image
        java::String path = writtenFile("vitral_wrong.dds", files[i]);
        Image *image = ImagePersistence::importImage(java::File(path));
        EXPECT_EQ(nullptr, image) << "case " << i;
        delete image;
        std::remove(path.c_str());
    }
}

namespace {

// FNV-1a of the red, green and blue bytes of an image, from its top row: the
// hashes of the GIF tests are those of `convert FILE -depth 8 rgb:-`
// (ImageMagick) for the same files.
unsigned int rgbHash(RGBImageUncompressed *image) {
    unsigned int hash = 2166136261u;
    RGBPixel pixel;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            image->getPixelRgb(x, y, &pixel);
            unsigned char bytes[3] = {static_cast<unsigned char>(pixel.getR()), static_cast<unsigned char>(pixel.getG()),
                                      static_cast<unsigned char>(pixel.getB())};
            for ( unsigned char byte : bytes ) {
                hash = (hash ^ byte) * 16777619u;
            }
        }
    }
    return hash;
}

}

TEST(ImagePersistenceTest, given_gifWithGlobalColorTable_when_importing_then_decodesItsLzwCodes) {
    // 1. Arrange
    // 3x2 GIF89a (ImageMagick), global table of 8 entries, codes of 3 bits
    java::String path = writtenFile("vitral_plain.gif", {
        0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x03, 0x00, 0x02, 0x00, 0xf2, 0x04,
        0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x21, 0xf9, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00,
        0x00, 0x00, 0x03, 0x00, 0x02, 0x00, 0x00, 0x03, 0x04, 0x18, 0x32, 0x40,
        0x90, 0x00, 0x3b});

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
    RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgba);
    EXPECT_EQ(3, image->getXSize());
    EXPECT_EQ(2, image->getYSize());
    EXPECT_EQ("255 0 0", rgbOf(image, 0, 0));
    EXPECT_EQ("0 255 0", rgbOf(image, 1, 0));
    EXPECT_EQ("0 0 255", rgbOf(image, 2, 0));
    EXPECT_EQ("0 0 0", rgbOf(image, 0, 1));
    EXPECT_EQ("255 255 255", rgbOf(image, 1, 1));
    EXPECT_EQ("0 0 0", rgbOf(image, 2, 1));
    EXPECT_EQ("255 255 255 255", rgbaOf(imageRgba, 1, 1));
    delete image;
    delete imageRgba;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_interlacedGifWithTransparentColor_when_importing_then_placesItsRowsAndAlpha) {
    // 1. Arrange
    // 5x9 interlaced GIF89a (ImageMagick): its 9 rows go in the 4 passes; the
    // graphic control extension makes entry 5 transparent, at (2, 4)
    java::String path = writtenFile("vitral_interlaced.gif", {
        0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x05, 0x00, 0x09, 0x00, 0xf2, 0x00,
        0x00, 0x13, 0x21, 0x2f, 0x10, 0x20, 0x30, 0x59, 0x3d, 0x21, 0x00, 0xff,
        0x00, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x21, 0xf9, 0x04, 0x01, 0x00, 0x00, 0x05, 0x00, 0x2c, 0x00, 0x00,
        0x00, 0x00, 0x05, 0x00, 0x09, 0x00, 0x40, 0x03, 0x11, 0x48, 0x10, 0x31,
        0x1c, 0x80, 0xc0, 0xb2, 0xe2, 0x7a, 0x56, 0x88, 0x17, 0x34, 0xf7, 0x8f,
        0x96, 0x00, 0x00, 0x3b});

    // Action
    RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
    RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(java::File(path));

    // Assert
    ASSERT_NE(nullptr, image);
    ASSERT_NE(nullptr, imageRgba);
    EXPECT_EQ(5, image->getXSize());
    EXPECT_EQ(9, image->getYSize());
    // A row of each pass: 0 (first), 4 (second), 2 and 6 (third), 1 and 7 (fourth)
    EXPECT_EQ("255 128 0", rgbOf(image, 0, 0));
    EXPECT_EQ("0 255 0", rgbOf(image, 4, 0));
    EXPECT_EQ("19 33 47", rgbOf(image, 1, 4));
    EXPECT_EQ("255 128 0", rgbOf(image, 1, 2));
    EXPECT_EQ("255 128 0", rgbOf(image, 3, 6));
    EXPECT_EQ("89 61 33", rgbOf(image, 0, 1));
    EXPECT_EQ("89 61 33", rgbOf(image, 4, 7));
    EXPECT_EQ("255 128 0", rgbOf(image, 4, 8));
    EXPECT_EQ("0 0 0", rgbOf(image, 2, 4));
    EXPECT_EQ("0 0 0 0", rgbaOf(imageRgba, 2, 4));
    EXPECT_EQ("19 33 47 255", rgbaOf(imageRgba, 3, 4));
    delete image;
    delete imageRgba;
    std::remove(path.c_str());
}

TEST(ImagePersistenceTest, given_iconsOfTheGuiDefinitions_when_importing_then_matchesImageMagick) {
    // 1. Arrange
    // The GIF icons of etc/gui: 30x22, up to 135 colors, codes of up to 9 bits
    const char *const names[] = {"f_load", "f_new", "f_quit", "f_save"};
    const unsigned int hashes[] = {0x415d6954u, 0xd527acd0u, 0x0ebf3e6au, 0x2c8f16ceu};

    for ( int i = 0; i < 4; i++ ) {
        java::String path = java::String(VITRAL_REPOSITORY_ROOT "/etc/icons/") + names[i] + ".gif";

        // Action
        RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
        RGBAImageUncompressed *imageRgba = ImagePersistence::importRGBA(java::File(path));

        // Assert
        ASSERT_NE(nullptr, image) << names[i];
        ASSERT_NE(nullptr, imageRgba) << names[i];
        EXPECT_EQ(30, image->getXSize()) << names[i];
        EXPECT_EQ(22, image->getYSize()) << names[i];
        EXPECT_EQ(hashes[i], rgbHash(image)) << names[i];
        EXPECT_EQ(30, imageRgba->getXSize()) << names[i];
        delete image;
        delete imageRgba;
    }
}

TEST(ImagePersistenceTest, given_filesThatAreNotGifImages_when_importingGif_then_givesNoImage) {
    // 1. Arrange
    java::String notGif = writtenFile("vitral_not.gif", textBytes("GIF88a......"));
    java::String truncated = writtenFile("vitral_truncated.gif", {
        0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x03, 0x00, 0x02, 0x00, 0xf2, 0x04, 0x00, 0x00});
    java::String withoutImages = writtenFile("vitral_empty.gif", {
        0x47, 0x49, 0x46, 0x38, 0x37, 0x61, 0x01, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x3b});

    // Action and assert
    for ( const java::String &path : {notGif, truncated, withoutImages} ) {
        EXPECT_EQ(nullptr, ImagePersistence::importRGBA(java::File(path))) << path.c_str();
        RGBImageUncompressed *image = ImagePersistence::importRGB(java::File(path));
        EXPECT_EQ(nullptr, image) << path.c_str();
        delete image;
        std::remove(path.c_str());
    }
}

TEST(ImagePersistenceTest, given_indexedImage_when_exportingPng8bitIndexed_then_writesItsPaletteAndIndexes) {
    // 1. Arrange
    // The color i is (10 i, 255 - i, 7); the index 200 is beyond the palette
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    RGBColorPalette *palette = new RGBColorPalette();
    palette->init(5);
    for ( int i = 0; i < 5; i++ ) {
        palette->setColorAt(i, 10 * i / 255.0, (255 - i) / 255.0, 7 / 255.0);
    }
    IndexedColorImageUncompressed image(palette);
    image.init(3, 2);
    const int indexes[] = {0, 1, 2, 3, 4, 200};
    for ( int i = 0; i < 6; i++ ) {
        image.putPixel(i % 3, i / 3, (char)indexes[i]);
    }
    java::String path = java::String(testing::TempDir().c_str()) + "vitral_indexed.png";
    java::File file(path.c_str());
    MemoryOutputStream os;

    // Action
    const bool exportedToFile = ImagePersistence::exportPNG_8bitIndexed(file, &image);
    const bool exported = ImagePersistence::exportPNG_8bitIndexed(os, &image);
    RGBImageUncompressed *imported = ImagePersistence::importRGB(file);
    std::remove(path.c_str());

    // Assert
    // The signature, IHDR (8 bits, color type 3), then PLTE with its 5 colors
    ASSERT_TRUE(exportedToFile);
    ASSERT_TRUE(exported);
    ASSERT_GT(os.bytes.size(), 60u);
    EXPECT_EQ(8, os.bytes[24]);
    EXPECT_EQ(3, os.bytes[25]);
    EXPECT_EQ(15, os.bytes[36]);
    EXPECT_EQ(0, std::memcmp("PLTE", os.bytes.data() + 37, 4));
    for ( int i = 0; i < 5; i++ ) {
        EXPECT_EQ(10 * i, os.bytes[41 + 3 * i]) << i;
        EXPECT_EQ(255 - i, os.bytes[42 + 3 * i]) << i;
        EXPECT_EQ(7, os.bytes[43 + 3 * i]) << i;
    }
    ASSERT_NE(nullptr, imported);
    ASSERT_EQ(3, imported->getXSize());
    ASSERT_EQ(2, imported->getYSize());
    EXPECT_EQ("0 255 7", rgbOf(imported, 0, 0));
    EXPECT_EQ("10 254 7", rgbOf(imported, 1, 0));
    EXPECT_EQ("20 253 7", rgbOf(imported, 2, 0));
    EXPECT_EQ("30 252 7", rgbOf(imported, 0, 1));
    EXPECT_EQ("40 251 7", rgbOf(imported, 1, 1));
    EXPECT_EQ("40 251 7", rgbOf(imported, 2, 1));
    delete imported;
}

TEST(ImagePersistenceTest, given_grayPalettes_when_exportingPng8bitIndexed_then_keepsUpTo256Colors) {
    // 1. Arrange
    // Without a palette, the image has the 256 gray levels; the other one has 300 colors
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Built without PNG support";
#endif
    IndexedColorImageUncompressed gray;
    gray.init(1, 1);
    RGBColorPalette *large = new RGBColorPalette();
    large->init(300);
    IndexedColorImageUncompressed image(large);
    image.init(1, 1);

    for ( IndexedColorImageUncompressed *each : {&gray, &image} ) {
        MemoryOutputStream os;

        // Action
        const bool exported = ImagePersistence::exportPNG_8bitIndexed(os, each);

        // Assert
        ASSERT_TRUE(exported);
        ASSERT_GT(os.bytes.size(), 41u);
        EXPECT_EQ(3, os.bytes[25]);
        EXPECT_EQ(768, os.bytes[35] * 256 + os.bytes[36]);
    }
}

TEST(ImagePersistenceTest, given_noPixelsOrColors_when_exportingPng8bitIndexed_then_writesNothing) {
    // 1. Arrange
    IndexedColorImageUncompressed withoutPixels;
    RGBColorPalette *empty = new RGBColorPalette();
    empty->init(0);
    IndexedColorImageUncompressed withoutColors(empty);
    withoutColors.init(1, 1);
    MemoryOutputStream os;

    // Action and assert
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, nullptr));
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, &withoutPixels));
    EXPECT_FALSE(ImagePersistence::exportPNG_8bitIndexed(os, &withoutColors));
    EXPECT_TRUE(os.bytes.empty());
}

namespace {

/// The path of a file of this process in the folder of the tests, which is not created
java::String pathOf(const char *name) {
    return java::String(testing::TempDir().c_str()) + "vitral_" +
        std::to_string(static_cast<long>(getpid())).c_str() + "_" + name;
}

/// A file of this process that is removed at the end of its block
class TestFile {
  private:
    java::String path;

  public:
    TestFile(const char *name, const std::vector<unsigned char> &content) : path(pathOf(name)) {
        std::FILE *fd = std::fopen(path.c_str(), "wb");
        if ( fd != nullptr ) {
            std::fwrite(content.data(), 1, content.size(), fd);
            std::fclose(fd);
        }
    }
    ~TestFile() { std::remove(path.c_str()); }

    java::File file() const { return java::File(path); }
};

std::vector<unsigned char> prefixOf(const std::vector<unsigned char> &bytes, size_t length) {
    return std::vector<unsigned char>(bytes.begin(), bytes.begin() + static_cast<long>(length));
}

std::vector<unsigned char> contentOf(const java::File &file) {
    std::vector<unsigned char> bytes;
    std::FILE *fd = std::fopen(file.getPath().c_str(), "rb");
    int c;
    while ( fd != nullptr && (c = std::fgetc(fd)) != EOF ) {
        bytes.push_back(static_cast<unsigned char>(c));
    }
    if ( fd != nullptr ) {
        std::fclose(fd);
    }
    return bytes;
}

// 3x2 GIF89a (ImageMagick): the block of the image starts at 45, the size of
// its codes is at 55 and its codes, a block of 4 bytes, end at 62
std::vector<unsigned char> gifFile() {
    return {
        0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x03, 0x00, 0x02, 0x00, 0xf2, 0x04,
        0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00,
        0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x21, 0xf9, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00,
        0x00, 0x00, 0x03, 0x00, 0x02, 0x00, 0x00, 0x03, 0x04, 0x18, 0x32, 0x40,
        0x90, 0x00, 0x3b};
}

}

TEST(ImagePersistenceTest, given_gifsCutAtAnyByteOfTheirImage_when_importing_then_givesNoImage) {
    // 1. Arrange
    const std::vector<unsigned char> whole = gifFile();
    const size_t endOfTheImage = 62;

    for ( size_t length = 0; length <= endOfTheImage; length++ ) {
        TestFile file("cut.gif", prefixOf(whole, length));
        ImagePersistenceGif gif;

        // Action
        RGBImageUncompressed *image = gif.importRGB(file.file());

        // Assert: only the trailer can be missing
        EXPECT_EQ(length == endOfTheImage, image != nullptr) << "length " << length;
        if ( image != nullptr ) {
            EXPECT_EQ(3, gif.getXSize());
            EXPECT_EQ(2, gif.getYSize());
        }
        delete image;
    }
}

TEST(ImagePersistenceTest, given_gifsWithWrongBlocks_when_importing_then_givesNoImage) {
    // 1. Arrange: an unknown block, images without columns and without rows, and codes of 0 and of 12 bits
    const size_t offsets[] = {45, 50, 52, 55, 55};
    const unsigned char values[] = {0x99, 0, 0, 0, 12};

    for ( int i = 0; i < 5; i++ ) {
        std::vector<unsigned char> content = gifFile();
        content[offsets[i]] = values[i];
        TestFile file("wrong.gif", content);

        // Action
        RGBImageUncompressed *image = ImagePersistence::importRGB(file.file());

        // Assert
        EXPECT_EQ(nullptr, image) << "case " << i;
        delete image;
    }
}

TEST(ImagePersistenceTest, given_gifsWithWrongCodes_when_importing_then_keepsTheirPixelsUpToThem) {
    // 1. Arrange: codes of 4 bits, the low half of a byte first. The code 8
    // clears the table, 9 ends the image, and 15 is not in the table yet
    const unsigned char codes[][2] = {{0x18, 0x0F}, {0xA8, 0x11}, {0x18, 0x09}};
    const char *const firstPixels[] = {"255 0 0", "0 0 0", "255 0 0"};

    for ( int i = 0; i < 3; i++ ) {
        std::vector<unsigned char> content = prefixOf(gifFile(), 56);
        const unsigned char block[] = {2, codes[i][0], codes[i][1], 0, 0x3b};
        content.insert(content.end(), block, block + 5);
        TestFile file("codes.gif", content);

        // Action
        RGBImageUncompressed *image = ImagePersistence::importRGB(file.file());

        // Assert: the pixels without a code have the color 0
        ASSERT_NE(nullptr, image) << "case " << i;
        EXPECT_EQ(firstPixels[i], rgbOf(image, 0, 0)) << "case " << i;
        EXPECT_EQ("0 0 0", rgbOf(image, 1, 0)) << "case " << i;
        EXPECT_EQ("0 0 0", rgbOf(image, 2, 1)) << "case " << i;
        delete image;
    }
}

TEST(ImagePersistenceTest, given_targasCutAtAnyByte_when_importing_then_givesNoImage) {
    // 1. Arrange: with a text and a color map to skip, and with packets
    const std::vector<unsigned char> plain = concatenated(targaHeader(2, 1, 2, 2, 2, 2, 24, 0), {
        'i', 'd', 9, 9, 9, 9, 9, 9,
        3, 2, 1, 6, 5, 4,
        9, 8, 7, 12, 11, 10});
    const std::vector<unsigned char> packets = concatenated(targaHeader(0, 0, 10, 0, 5, 1, 32, 0x28), {
        0x82, 3, 2, 1, 128,
        0x01, 6, 5, 4, 255, 9, 8, 7, 0});

    for ( const std::vector<unsigned char> &whole : {plain, packets} ) {
        for ( size_t length = 0; length <= whole.size(); length++ ) {
            TestFile file("cut.tga", prefixOf(whole, length));
            ImagePersistenceTarga targa;

            // Action
            RGBImageUncompressed *image = targa.importRGB(file.file());
            RGBAImageUncompressed *imageRgba = targa.importRGBA(file.file());

            // Assert
            EXPECT_EQ(length == whole.size(), image != nullptr) << "length " << length;
            EXPECT_EQ(length == whole.size(), imageRgba != nullptr) << "length " << length;
            delete image;
            delete imageRgba;
        }
    }
}

TEST(ImagePersistenceTest, given_ppmsWithAWrongHeader_when_importing_then_givesEmptyImages) {
    // 1. Arrange: headers that end before their last line, sizes that are
    // not positive and an empty line instead of the size
    const char *const texts[] = {"", "P6\n", "P6\n2 2\n", "P6\n2 2", "P6\n0 5\n255\n", "P6\n5 -1\n255\n", "P6\n7\n255\n",
        "P6\n\n255\nabc"};

    for ( const char *text : texts ) {
        TestFile file("header.ppm", textBytes(text));

        // Action
        // Java throws ImageNotRecognizedException; here the image is empty
        RGBImageUncompressed *image = ImagePersistence::importRGB(file.file());

        // Assert
        ASSERT_NE(nullptr, image) << text;
        EXPECT_EQ(0, image->getXSize()) << text;
        EXPECT_EQ(0, image->getYSize()) << text;
        delete image;
    }
}

TEST(ImagePersistenceTest, given_missingOrUnreadableFiles_when_importing_then_givesNoPixels) {
    // 1. Arrange
    const std::vector<unsigned char> signature = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    TestFile cutPng("cut.png", signature);
    TestFile notPng("not.png", textBytes("not an image"));
    TestFile withoutExtension("without_extension", textBytes("P6\n1 1\n255\nabc"));
    const java::File missing[] = {java::File(pathOf("missing.jpg")), java::File(pathOf("missing.png")),
        java::File(pathOf("missing.ppm"))};
    const java::File files[] = {missing[0], missing[1], missing[2], cutPng.file(), notPng.file(),
        withoutExtension.file()};

    for ( const java::File &file : files ) {
        // Action
        RGBImageUncompressed *image = ImagePersistence::importRGB(file);
        IndexedColorImageUncompressed *indexed = ImagePersistence::importIndexedColor(file);

        // Assert
        ASSERT_NE(nullptr, image) << file.getPath().c_str();
        ASSERT_NE(nullptr, indexed) << file.getPath().c_str();
        EXPECT_EQ(0, image->getXSize()) << file.getPath().c_str();
        EXPECT_EQ(0, indexed->getXSize()) << file.getPath().c_str();
        delete image;
        delete indexed;
    }
    EXPECT_EQ(nullptr, ImagePersistence::importRGBA(missing[1]));
    EXPECT_EQ(nullptr, ImagePersistence::importRGBA(cutPng.file()));
    EXPECT_EQ(nullptr, ImagePersistence::importRGBA(notPng.file()));
}

TEST(ImagePersistenceTest, given_aColorImage_when_importingIndexedColor_then_itsIndexesAreItsLuminances) {
    // 1. Arrange: red, green, blue, white, and (10, 20, 30)
    std::vector<unsigned char> content = textBytes("P6\n5 1\n255\n");
    const unsigned char pixels[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255, 10, 20, 30};
    content.insert(content.end(), pixels, pixels + 15);
    TestFile file("luminance.ppm", content);

    // Action
    IndexedColorImageUncompressed *image = ImagePersistence::importIndexedColor(file.file());

    // Assert: 0.299 red + 0.587 green + 0.114 blue, truncated
    ASSERT_NE(nullptr, image);
    ASSERT_EQ(5, image->getXSize());
    ASSERT_EQ(1, image->getYSize());
    const int expected[] = {76, 149, 29, 255, 18};
    for ( int x = 0; x < 5; x++ ) {
        EXPECT_EQ(expected[x], image->getPixel(x, 0) & 0xff) << "pixel " << x;
    }
    delete image;
}

TEST(ImagePersistenceTest, given_wrongSgiFiles_when_importingIndexedColor_then_givesEmptyGrayImages) {
    // 1. Arrange: 2x1, with rows in packets: a run of 2 pixels of value 7
    std::vector<unsigned char> whole(512, 0);
    const unsigned char header[] = {1, 218, 1, 1, 0, 2, 0, 2, 0, 1, 0, 1};
    std::copy(header, header + 12, whole.begin());
    const unsigned char data[] = {0, 0, 2, 8, 0, 0, 0, 3, 0x02, 7, 0};
    whole.insert(whole.end(), data, data + 11);
    std::vector<unsigned char> otherMagic = whole;
    otherMagic[1] = 0;
    const std::vector<unsigned char> wrong[] = {prefixOf(whole, 100), otherMagic, prefixOf(whole, 514),
        prefixOf(whole, 518)};

    // Action
    TestFile wholeFile("whole.bw", whole);
    IndexedColorImageUncompressed *valid = ImagePersistence::importIndexedColor(wholeFile.file());
    IndexedColorImageUncompressed *missing =
        ImagePersistence::importIndexedColor(java::File(pathOf("missing.sgi")));

    // Assert
    ASSERT_NE(nullptr, valid);
    ASSERT_NE(nullptr, missing);
    ASSERT_EQ(2, valid->getXSize());
    EXPECT_EQ(7, valid->getPixel(1, 0));
    EXPECT_EQ(0, missing->getXSize());
    delete valid;
    delete missing;
    for ( const std::vector<unsigned char> &content : wrong ) {
        TestFile file("wrong.bw", content);
        IndexedColorImageUncompressed *image = ImagePersistence::importIndexedColor(file.file());
        ASSERT_NE(nullptr, image);
        EXPECT_EQ(0, image->getXSize()) << content.size() << " bytes";
        delete image;
    }
}

TEST(ImagePersistenceTest, given_filesOfOtherFormats_when_importingAnImage_then_onlyDdsIsCompressed) {
    // 1. Arrange
    std::vector<unsigned char> dxt3 = ddsFile();
    dxt3[87] = '3';
    dxt3.resize(128 + 16, 0);
    TestFile ddsImage("dxt3.dds", dxt3);
    TestFile withoutBlocks("blocks.dds", prefixOf(ddsFile(), 128));
    TestFile ppm("image.ppm", textBytes("P6\n1 1\n255\nabc"));

    // Action
    Image *compressed = ImagePersistence::importImage(ddsImage.file());
    Image *empty = ImagePersistence::importImage(withoutBlocks.file());
    Image *missing = ImagePersistence::importImage(java::File(pathOf("missing.dds")));
    Image *plain = ImagePersistence::importImage(ppm.file());

    // Assert
    const int expectedFormat = RGBAImageCompressed::COMPRESSION_DXT3;
    ASSERT_NE(nullptr, dynamic_cast<RGBAImageCompressed *>(compressed));
    EXPECT_EQ(expectedFormat, dynamic_cast<RGBAImageCompressed *>(compressed)->getCompressionFormat());
    EXPECT_EQ(nullptr, empty);
    EXPECT_EQ(nullptr, missing);
    ASSERT_NE(nullptr, dynamic_cast<RGBImageUncompressed *>(plain));
    EXPECT_EQ("97 98 99", rgbOf(dynamic_cast<RGBImageUncompressed *>(plain), 0, 0));
    delete compressed;
    delete plain;
}

TEST(ImagePersistenceTest, given_compressedDds_when_importingRgba_then_itsFirstRowIsTheFirstOneInMemory) {
    // 1. Arrange: the first row of the block has its first color, red, and the others the second one, blue
    std::vector<unsigned char> content = ddsFile();
    content[128] = 0x00;
    content[129] = 0xf8;
    content[130] = 0x1f;
    content[131] = 0x00;
    content[132] = 0x00;
    content[133] = content[134] = content[135] = 0x55;
    TestFile file("rows.dds", content);

    // Action
    RGBAImageUncompressed *image = ImagePersistence::importRGBA(file.file());
    RGBAImageUncompressed *missing = ImagePersistence::importRGBA(java::File(pathOf("missing.dds")));

    // Assert
    ASSERT_NE(nullptr, image);
    EXPECT_EQ(4, image->getXSize());
    EXPECT_EQ(4, image->getYSize());
    const char *pixels = image->getRawImageDirectBuffer();
    const std::vector<unsigned char> first(pixels, pixels + 4);
    const std::vector<unsigned char> second(pixels + 16, pixels + 20);
    EXPECT_EQ((std::vector<unsigned char>{255, 0, 0, 255}), first);
    EXPECT_EQ((std::vector<unsigned char>{0, 0, 255, 255}), second);
    EXPECT_EQ(nullptr, missing);
    delete image;
}

TEST(ImagePersistenceTest, given_ddsOfPlainColorsOrGrays_when_importing_then_isNotCompressed) {
    // 1. Arrange: 2 x 1 pixels of blue, green, red and alpha, and of 8 bits
    std::vector<unsigned char> colors = ddsFile();
    colors[12] = 1;
    colors[16] = 2;
    colors[80] = 0x41;
    std::vector<unsigned char> grays = colors;
    colors[88] = 32;
    colors[94] = 0xff;
    colors[97] = 0xff;
    colors[100] = 0xff;
    colors[107] = 0xff;
    grays[88] = 8;
    for ( int i = 0; i < 8; i++ ) {
        colors[128 + i] = static_cast<unsigned char>(i + 1);
        grays[128 + i] = static_cast<unsigned char>(i + 1);
    }
    TestFile colorFile("colors.dds", colors);
    TestFile grayFile("grays.dds", grays);

    // Action
    Image *generic = ImagePersistence::importImage(colorFile.file());
    RGBAImageUncompressed *gray = ImagePersistence::importRGBA(grayFile.file());

    // Assert
    RGBAImageUncompressed *color = dynamic_cast<RGBAImageUncompressed *>(generic);
    ASSERT_NE(nullptr, color);
    ASSERT_NE(nullptr, gray);
    const char *colorPixels = color->getRawImageDirectBuffer();
    const char *grayPixels = gray->getRawImageDirectBuffer();
    EXPECT_EQ((std::vector<unsigned char>{3, 2, 1, 4, 7, 6, 5, 8}),
        std::vector<unsigned char>(colorPixels, colorPixels + 8));
    EXPECT_EQ((std::vector<unsigned char>{1, 1, 1, 255, 2, 2, 2, 255}),
        std::vector<unsigned char>(grayPixels, grayPixels + 8));
    delete generic;
    delete gray;
}

TEST(ImagePersistenceTest, given_noImageOrNoPlaceForIt_when_exporting_then_writesNothing) {
    // 1. Arrange
    RGBImageUncompressed image;
    image.init(1, 1);
    RGBImageUncompressed withoutPixels;
    const java::File target(pathOf("nothing"));
    const java::File folder(testing::TempDir().c_str());
    const java::File insideMissingFolder(pathOf("missing_folder") + "/image");
    MemoryOutputStream os;

    // Action and assert
    EXPECT_FALSE(ImagePersistence::exportPPM(target, nullptr));
    EXPECT_FALSE(ImagePersistence::exportPPM(os, nullptr));
    EXPECT_FALSE(ImagePersistence::exportRGBE(target, nullptr));
    EXPECT_FALSE(ImagePersistence::exportRGBE(os, nullptr));
    EXPECT_FALSE(ImagePersistence::exportJPEG(target, nullptr));
    EXPECT_FALSE(ImagePersistence::exportPNG(target, nullptr));
    EXPECT_FALSE(ImagePersistence::exportPNG(os, nullptr));
    EXPECT_FALSE(ImagePersistence::exportPNG(os, &withoutPixels));
    EXPECT_FALSE(ImagePersistence::exportPNG(folder, &image));
    EXPECT_FALSE(ImagePersistence::exportPNG(insideMissingFolder, &image));
    EXPECT_FALSE(ImagePersistence::exportJPEG(insideMissingFolder, &image));
    EXPECT_TRUE(os.bytes.empty());
    EXPECT_FALSE(target.exists());
}

TEST(ImagePersistenceTest, given_anImage_when_exportingJpeg_then_itsQualityGoesFrom0To100) {
#ifndef VITRAL_WITH_JPEG
    GTEST_SKIP() << "Vitral was built without JPEG";
#endif
    // 1. Arrange: smooth, as what the format is made for
    RGBImageUncompressed image;
    image.init(32, 16);
    for ( int y = 0; y < 16; y++ ) {
        for ( int x = 0; x < 32; x++ ) {
            image.putPixel(x, y, static_cast<char>(8 * x), static_cast<char>(100 + 4 * y), static_cast<char>(60));
        }
    }
    const int qualities[] = {-5, 0, 100, 250};
    std::vector<unsigned char> contents[4];

    // Action
    for ( int i = 0; i < 4; i++ ) {
        TestFile file("quality.jpg", {});
        ASSERT_TRUE(ImagePersistence::exportJPEG(file.file(), &image, qualities[i]));
        contents[i] = contentOf(file.file());
    }
    TestFile best("best.jpg", contents[2]);
    RGBImageUncompressed *imported = ImagePersistence::importRGB(best.file());

    // Assert
    EXPECT_EQ(contents[1], contents[0]);
    EXPECT_EQ(contents[2], contents[3]);
    EXPECT_LT(contents[1].size(), contents[2].size());
    ASSERT_NE(nullptr, imported);
    ASSERT_EQ(32, imported->getXSize());
    ASSERT_EQ(16, imported->getYSize());
    RGBPixel expected;
    RGBPixel actual;
    for ( int x = 0; x < 32; x++ ) {
        image.getPixelRgb(x, 9, &expected);
        imported->getPixelRgb(x, 9, &actual);
        EXPECT_NEAR(expected.getR() & 0xff, actual.getR() & 0xff, 6) << "pixel " << x;
        EXPECT_NEAR(expected.getG() & 0xff, actual.getG() & 0xff, 6) << "pixel " << x;
        EXPECT_NEAR(expected.getB() & 0xff, actual.getB() & 0xff, 6) << "pixel " << x;
    }
    delete imported;
}

TEST(ImagePersistenceTest, given_anImageWiderThanWhatPngAllows_when_exporting_then_givesFalse) {
#ifndef VITRAL_WITH_PNG
    GTEST_SKIP() << "Vitral was built without PNG";
#endif
    // 1. Arrange: libpng takes up to a million columns
    RGBImageUncompressed image;
    image.init(1000001, 1);
    MemoryOutputStream os;

    // Action
    const bool exported = ImagePersistence::exportPNG(os, &image);

    // Assert
    EXPECT_TRUE(ImagePersistence::isPngExportAvailable());
    EXPECT_FALSE(exported);
}

TEST(ImagePersistenceTest, given_aTarga_when_printingItsInformation_then_tellsTheFieldsOfItsHeader) {
    // 1. Arrange
    TestFile file("printed.tga", concatenated(targaHeader(2, 1, 2, 2, 2, 1, 24, 32), {
        'i', 'd', 9, 9, 9, 9, 9, 9, 3, 2, 1, 6, 5, 4}));
    ImagePersistenceTarga targa;
    delete targa.importRGB(file.file());

    // Action
    testing::internal::CaptureStdout();
    targa.printInfo();
    const std::string text = testing::internal::GetCapturedStdout();

    // Assert
    EXPECT_EQ("idLength: 2\ncolorMapType: 1\nimageType: 2\ncMapStart: 0\ncMapLength: 2\ncMapDepth: 24\n"
              "xOffset: 0\nyOffset: 0\nxSize: 2\nySize: 1\npixelDepth: 24\nimageDescriptor: 32\n",
              text);
}
