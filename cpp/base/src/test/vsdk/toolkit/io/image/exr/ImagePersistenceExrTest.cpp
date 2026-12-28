#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include <gtest/gtest.h>
#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/image/exr/ImagePersistenceExr.h"
#include "vsdk/toolkit/media/image/HalfFloatMipmaps.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

typedef std::unique_ptr<RGBAImageHDRUncompressed> ImagePointer;

static std::string pathOf(const char *name)
{
    return testing::TempDir() + "vitral_" + name;
}

TEST(ImagePersistenceExrTest, given_filesThatAreNotExr_when_imported_then_thereIsNoImage) {
    // Arrange
    const std::string path = pathOf("wrong.exr");
    FILE *file = std::fopen(path.c_str(), "wb");
    std::fputs("This is not a picture", file);
    std::fclose(file);

    // Action
    const ImagePointer wrong(ImagePersistence::importRGBAHDR(java::File(path.c_str())));
    const ImagePointer missing(ImagePersistence::importRGBAHDR(java::File(pathOf("missing.exr").c_str())));
    const ImagePointer other(ImagePersistence::importRGBAHDR(java::File(pathOf("other.png").c_str())));

    // Assert
    EXPECT_EQ(nullptr, wrong);
    EXPECT_EQ(nullptr, missing);
    EXPECT_EQ(nullptr, other);
    std::remove(path.c_str());
}

#ifdef VITRAL_WITH_OPENEXR

#include <ImfChannelList.h>
#include <ImfFrameBuffer.h>
#include <ImfHeader.h>
#include <ImfMultiPartOutputFile.h>
#include <ImfOutputFile.h>
#include <ImfOutputPart.h>
#include <ImfPartType.h>
#include <ImfRgbaFile.h>
#include <ImfTiledRgbaFile.h>

namespace Exr = OPENEXR_IMF_NAMESPACE;

// Larger than the blocks of rows of all the compressions, and not a multiple of them
static const int WIDTH = 70;
static const int HEIGHT = 46;

/// Smooth, for the compressions with losses, and larger than 1
static float colorAt(int x, int y, int channel)
{
    return channel == 3 ? 0.5f : 0.25f + 0.0625f * static_cast<float>(x + y) + static_cast<float>(channel);
}

static std::vector<Exr::Rgba> createPixels()
{
    std::vector<Exr::Rgba> pixels;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            pixels.push_back(Exr::Rgba(colorAt(x, y, 0), colorAt(x, y, 1), colorAt(x, y, 2), colorAt(x, y, 3)));
        }
    }
    return pixels;
}

static ImagePointer readAndRemove(const std::string &path)
{
    ImagePointer image(ImagePersistence::importRGBAHDR(java::File(path.c_str())));
    std::remove(path.c_str());
    return image;
}

/// @param tolerance the largest difference, relative to the value
static void expectColors(const RGBAImageHDRUncompressed *image, float tolerance, bool opaque, const std::string &what)
{
    ASSERT_NE(nullptr, image) << what;
    ASSERT_EQ(WIDTH, image->getXSize()) << what;
    ASSERT_EQ(HEIGHT, image->getYSize()) << what;
    int wrong = 0;
    for ( int y = 0; y < HEIGHT; y++ ) {
        for ( int x = 0; x < WIDTH; x++ ) {
            RGBAPixelHDR pixel;
            image->getPixel(x, y, &pixel);
            const unsigned short found[] = {pixel.getR(), pixel.getG(), pixel.getB(), pixel.getA()};
            for ( int channel = 0; channel < 4; channel++ ) {
                const float expected = channel == 3 && opaque ? 1.0f : colorAt(x, y, channel);
                const float difference = std::fabs(HalfFloatMipmaps::decode(found[channel]) - expected);
                wrong += difference <= tolerance * expected ? 0 : 1;
            }
        }
    }
    EXPECT_EQ(0, wrong) << what;
}

TEST(ImagePersistenceExrTest, given_eachCompression_when_imported_then_thePixelsAreThere) {
    ASSERT_TRUE(ImagePersistenceExr::isLibraryAvailable());
    const struct {
        Exr::Compression compression;
        float tolerance;
        const char *name;
    } cases[] = {{Exr::NO_COMPRESSION, 0.0f, "none"}, {Exr::RLE_COMPRESSION, 0.0f, "rle"},
        {Exr::ZIPS_COMPRESSION, 0.0f, "zips"}, {Exr::ZIP_COMPRESSION, 0.0f, "zip"},
        {Exr::PIZ_COMPRESSION, 0.0f, "piz"}, {Exr::PXR24_COMPRESSION, 0.0f, "pxr24"},
        {Exr::B44_COMPRESSION, 0.05f, "b44"}, {Exr::B44A_COMPRESSION, 0.05f, "b44a"},
        {Exr::DWAA_COMPRESSION, 0.05f, "dwaa"}, {Exr::DWAB_COMPRESSION, 0.05f, "dwab"}};
    const std::vector<Exr::Rgba> pixels = createPixels();
    for ( const auto &each : cases ) {
        // Arrange
        const std::string path = pathOf(each.name) + ".exr";
        {
            Exr::RgbaOutputFile file(path.c_str(), WIDTH, HEIGHT, Exr::WRITE_RGBA, 1.0f,
                IMATH_NAMESPACE::V2f(0.0f, 0.0f), 1.0f, Exr::INCREASING_Y, each.compression);
            file.setFrameBuffer(pixels.data(), 1, WIDTH);
            file.writePixels(HEIGHT);
        }

        // Action
        const ImagePointer image = readAndRemove(path);

        // Assert
        expectColors(image.get(), each.tolerance, false, each.name);
    }
}

TEST(ImagePersistenceExrTest, given_tilesWithLevels_when_imported_then_theLargestOneIsRead) {
    // Arrange
    const std::string path = pathOf("tiles.exr");
    const std::vector<Exr::Rgba> pixels = createPixels();
    {
        Exr::TiledRgbaOutputFile file(path.c_str(), WIDTH, HEIGHT, 32, 32, Exr::MIPMAP_LEVELS, Exr::ROUND_DOWN,
            Exr::WRITE_RGB);
        file.setFrameBuffer(pixels.data(), 1, WIDTH);
        for ( int level = 0; level < file.numLevels(); level++ ) {
            file.writeTiles(0, file.numXTiles(level) - 1, 0, file.numYTiles(level) - 1, level);
        }
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    expectColors(image.get(), 0.0f, true, "tiles");
}

TEST(ImagePersistenceExrTest, given_aWindowOutOfTheOriginAndRowsFromTheBottom_when_imported_then_itsPixelsAreInOrder) {
    // Arrange
    const std::string path = pathOf("window.exr");
    const std::vector<Exr::Rgba> pixels = createPixels();
    const IMATH_NAMESPACE::Box2i display(IMATH_NAMESPACE::V2i(0, 0), IMATH_NAMESPACE::V2i(199, 199));
    const IMATH_NAMESPACE::Box2i data(
        IMATH_NAMESPACE::V2i(-10, 20), IMATH_NAMESPACE::V2i(-10 + WIDTH - 1, 20 + HEIGHT - 1));
    {
        Exr::RgbaOutputFile file(path.c_str(), display, data, Exr::WRITE_RGBA, 1.0f,
            IMATH_NAMESPACE::V2f(0.0f, 0.0f), 1.0f, Exr::DECREASING_Y, Exr::ZIP_COMPRESSION);
        file.setFrameBuffer(pixels.data() + 10 - 20 * WIDTH, 1, WIDTH);
        file.writePixels(HEIGHT);
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    expectColors(image.get(), 0.0f, false, "window");
}

/// The planes of the colors, of 32 bits, one after another
static std::vector<float> createPlanes()
{
    std::vector<float> planes;
    for ( int channel = 0; channel < 3; channel++ ) {
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                planes.push_back(colorAt(x, y, channel));
            }
        }
    }
    return planes;
}

static void addPlanes(std::vector<float> &planes, const char *const *names, int count, Exr::Header &header,
    Exr::FrameBuffer &buffer)
{
    for ( int i = 0; i < count; i++ ) {
        header.channels().insert(names[i], Exr::Channel(Exr::FLOAT));
        buffer.insert(names[i], Exr::Slice(Exr::FLOAT, reinterpret_cast<char *>(&planes[i * WIDTH * HEIGHT]),
            sizeof(float), sizeof(float) * WIDTH));
    }
}

TEST(ImagePersistenceExrTest, given_channelsOf32Bits_when_imported_then_theyAreOf16) {
    // Arrange
    const std::string path = pathOf("floats.exr");
    const char *const names[] = {"R", "G", "B"};
    std::vector<float> planes = createPlanes();
    {
        Exr::Header header(WIDTH, HEIGHT);
        Exr::FrameBuffer buffer;
        addPlanes(planes, names, 3, header, buffer);
        Exr::OutputFile file(path.c_str(), header);
        file.setFrameBuffer(buffer);
        file.writePixels(HEIGHT);
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    expectColors(image.get(), 0.0f, true, "floats");
}

TEST(ImagePersistenceExrTest, given_severalParts_when_imported_then_theFirstOneIsRead) {
    // Arrange
    const std::string path = pathOf("parts.exr");
    const char *const names[] = {"R", "G", "B"};
    std::vector<float> planes = createPlanes();
    std::vector<float> zeros(planes.size(), 0.0f);
    {
        std::vector<Exr::Header> headers(2, Exr::Header(WIDTH, HEIGHT));
        std::vector<Exr::FrameBuffer> buffers(2);
        addPlanes(planes, names, 3, headers[0], buffers[0]);
        addPlanes(zeros, names, 3, headers[1], buffers[1]);
        headers[0].setName("first");
        headers[1].setName("second");
        for ( Exr::Header &header : headers ) {
            header.setType(Exr::SCANLINEIMAGE);
        }
        Exr::MultiPartOutputFile file(path.c_str(), headers.data(), 2);
        for ( int i = 0; i < 2; i++ ) {
            Exr::OutputPart part(file, i);
            part.setFrameBuffer(buffers[static_cast<size_t>(i)]);
            part.writePixels(HEIGHT);
        }
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    expectColors(image.get(), 0.0f, true, "parts");
}

TEST(ImagePersistenceExrTest, given_onlyLuminance_when_imported_then_theThreeColorsAreIt) {
    // Arrange
    const std::string path = pathOf("gray.exr");
    const char *const names[] = {"Y"};
    std::vector<float> planes = createPlanes();
    {
        Exr::Header header(WIDTH, HEIGHT);
        Exr::FrameBuffer buffer;
        addPlanes(planes, names, 1, header, buffer);
        Exr::OutputFile file(path.c_str(), header);
        file.setFrameBuffer(buffer);
        file.writePixels(HEIGHT);
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    ASSERT_NE(nullptr, image);
    RGBAPixelHDR pixel;
    image->getPixel(7, 3, &pixel);
    EXPECT_EQ(colorAt(7, 3, 0), HalfFloatMipmaps::decode(pixel.getR()));
    EXPECT_EQ(pixel.getR(), pixel.getG());
    EXPECT_EQ(pixel.getR(), pixel.getB());
    EXPECT_EQ(HalfFloatMipmaps::ONE + 0, pixel.getA());
}

TEST(ImagePersistenceExrTest, given_luminanceAndChroma_when_imported_then_itIsOfColors) {
    // Arrange
    const std::string path = pathOf("chroma.exr");
    const std::vector<Exr::Rgba> pixels = createPixels();
    {
        Exr::RgbaOutputFile file(path.c_str(), WIDTH, HEIGHT, Exr::WRITE_YC);
        file.setFrameBuffer(pixels.data(), 1, WIDTH);
        file.writePixels(HEIGHT);
    }

    // Action
    const ImagePointer image = readAndRemove(path);

    // Assert
    expectColors(image.get(), 0.05f, true, "chroma");
}

TEST(ImagePersistenceExrTest, given_onlyDepth_when_imported_then_thereIsNoImage) {
    // Arrange
    const std::string path = pathOf("depth.exr");
    const char *const names[] = {"Z"};
    std::vector<float> planes = createPlanes();
    {
        Exr::Header header(WIDTH, HEIGHT);
        Exr::FrameBuffer buffer;
        addPlanes(planes, names, 1, header, buffer);
        Exr::OutputFile file(path.c_str(), header);
        file.setFrameBuffer(buffer);
        file.writePixels(HEIGHT);
    }

    // Action and assert
    EXPECT_EQ(nullptr, readAndRemove(path));
}

#endif
