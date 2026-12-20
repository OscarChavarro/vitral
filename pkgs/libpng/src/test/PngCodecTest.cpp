// Host tests of Vitral's own libpng, through the calls ImagePersistence makes: the decoded samples of images of
// each color type in etc/ against the ones the system's libpng gives, the writer read back by the reader (rows
// longer than one stored deflate block among them), and files that are not PNG images.
#include <gtest/gtest.h>
#include <png.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

struct DecodedImage {
    bool ok;
    unsigned width;
    unsigned height;
    int colorType;
    std::vector<unsigned char> samples;
};

// FNV-1a, 64 bits
uint64_t hashOf(const std::vector<unsigned char> &bytes) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (unsigned char byte : bytes) {
        hash = (hash ^ byte) * 0x100000001b3ULL;
    }
    return hash;
}

// As ImagePersistence reads: 8 bit RGB, or RGBA with an opaque filler. No object with a destructor lives across
// the setjmp: the samples are copied out after the jump can no longer happen.
bool readPng(std::FILE *file, bool rgba, DecodedImage *image) {
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);
    unsigned char *pixels = nullptr;
    png_bytep *rows = nullptr;
    if (setjmp(png_jmpbuf(png))) {
        std::free(rows);
        std::free(pixels);
        png_destroy_read_struct(&png, &info, nullptr);
        return false;
    }
    png_init_io(png, file);
    png_read_info(png, info);
    unsigned width = png_get_image_width(png, info);
    unsigned height = png_get_image_height(png, info);
    int colorType = png_get_color_type(png, info);
    int bitDepth = png_get_bit_depth(png, info);
    if (bitDepth == 16) {
        png_set_strip_16(png);
    }
    if (colorType == PNG_COLOR_TYPE_PALETTE) {
        png_set_palette_to_rgb(png);
    }
    if (colorType == PNG_COLOR_TYPE_GRAY && bitDepth < 8) {
        png_set_expand_gray_1_2_4_to_8(png);
    }
    if (png_get_valid(png, info, PNG_INFO_tRNS)) {
        png_set_tRNS_to_alpha(png);
    }
    if (colorType == PNG_COLOR_TYPE_GRAY || colorType == PNG_COLOR_TYPE_GRAY_ALPHA) {
        png_set_gray_to_rgb(png);
    }
    if (rgba) {
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    } else if (colorType == PNG_COLOR_TYPE_RGB_ALPHA || colorType == PNG_COLOR_TYPE_GRAY_ALPHA) {
        png_set_strip_alpha(png);
    }
    png_read_update_info(png, info);
    size_t channels = rgba ? 4 : 3;
    pixels = (unsigned char *)std::malloc((size_t)width * height * channels);
    rows = (png_bytep *)std::malloc(sizeof(png_bytep) * height);
    for (unsigned y = 0; y < height; y++) {
        rows[y] = pixels + (size_t)y * width * channels;
    }
    png_read_image(png, rows);
    png_destroy_read_struct(&png, &info, nullptr);
    image->ok = true;
    image->width = width;
    image->height = height;
    image->colorType = colorType;
    image->samples.assign(pixels, pixels + (size_t)width * height * channels);
    std::free(rows);
    std::free(pixels);
    return true;
}

DecodedImage readPngFile(const std::string &path, bool rgba) {
    DecodedImage image = {false, 0, 0, -1, std::vector<unsigned char>()};
    std::FILE *file = std::fopen(path.c_str(), "rb");
    if (file != nullptr) {
        readPng(file, rgba, &image);
        std::fclose(file);
    }
    return image;
}

DecodedImage readPngBytes(const std::vector<unsigned char> &bytes) {
    DecodedImage image = {false, 0, 0, -1, std::vector<unsigned char>()};
    std::FILE *file = std::tmpfile();
    if (file != nullptr) {
        std::fwrite(bytes.data(), 1, bytes.size(), file);
        std::rewind(file);
        readPng(file, false, &image);
        std::fclose(file);
    }
    return image;
}

void appendBytes(png_structp png, png_bytep data, png_size_t length) {
    std::vector<unsigned char> *bytes = static_cast<std::vector<unsigned char> *>(png_get_io_ptr(png));
    bytes->insert(bytes->end(), data, data + length);
}

void flushNothing(png_structp) {
}

// As ImagePersistence writes: 8 bit RGB, or palette when colors is not negative, row by row, through a write function
bool writePng(unsigned width, unsigned height, const unsigned char *pixels, std::vector<unsigned char> *bytes,
              const png_color *palette = nullptr, int colors = -1) {
    const size_t channels = colors < 0 ? 3 : 1;
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        return false;
    }
    png_set_write_fn(png, bytes, appendBytes, flushNothing);
    png_set_IHDR(png, info, width, height, 8, colors < 0 ? PNG_COLOR_TYPE_RGB : PNG_COLOR_TYPE_PALETTE,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    if (colors >= 0) {
        png_set_PLTE(png, info, palette, colors);
    }
    png_write_info(png, info);
    for (unsigned y = 0; y < height; y++) {
        png_write_row(png, const_cast<png_bytep>(pixels + (size_t)y * width * channels));
    }
    png_write_end(png, nullptr);
    png_destroy_write_struct(&png, &info);
    return true;
}

std::vector<unsigned char> pattern(unsigned width, unsigned height) {
    std::vector<unsigned char> pixels((size_t)width * height * 3);
    uint32_t state = 12345;
    for (unsigned char &sample : pixels) {
        state = state * 1103515245U + 12345U;
        sample = (unsigned char)(state >> 24);
    }
    return pixels;
}

struct ExpectedImage {
    const char *path;
    unsigned width;
    unsigned height;
    int colorType;
    uint64_t rgbHash;
    uint64_t rgbaHash;
};

}

// The hashes are those of the samples the system's libpng 1.6 gives with the same calls
TEST(PngCodecTest, decodesAsLibpngDoes) {
    const ExpectedImage expected[] = {
        {"textures/miniearth.png", 1024, 512, PNG_COLOR_TYPE_RGB, 0x64d006f8e910e157ULL, 0},
        {"textures/jed1.png", 240, 128, PNG_COLOR_TYPE_GRAY, 0xfff166c5d211dadaULL, 0},
        {"icons/3dsmax7Icons/3dsmaxIcon1000.png", 24, 24, PNG_COLOR_TYPE_RGB, 0xcbf00a044eda8cc8ULL,
         0xb811e14438a7bde4ULL},
        {"icons/marker72.png", 24, 24, PNG_COLOR_TYPE_GRAY, 0xd40943fa202f3df1ULL, 0x1ec71c18ca311f49ULL},
        {"cursors/cursor_rotate.png", 32, 32, PNG_COLOR_TYPE_RGB_ALPHA, 0xf61d6ceb26950429ULL,
         0xe774dc025da92a5bULL},
    };
    for (const ExpectedImage &image : expected) {
        std::string path = std::string(VITRAL_REPOSITORY_ROOT) + "/etc/" + image.path;
        DecodedImage rgb = readPngFile(path, false);
        ASSERT_TRUE(rgb.ok) << path;
        EXPECT_EQ(image.width, rgb.width) << path;
        EXPECT_EQ(image.height, rgb.height) << path;
        EXPECT_EQ(image.colorType, rgb.colorType) << path;
        EXPECT_EQ(image.rgbHash, hashOf(rgb.samples)) << path;
        if (image.rgbaHash != 0) {
            DecodedImage rgba = readPngFile(path, true);
            ASSERT_TRUE(rgba.ok) << path;
            EXPECT_EQ(image.rgbaHash, hashOf(rgba.samples)) << path;
        }
    }
}

TEST(PngCodecTest, readsBackWhatItWrites) {
    // The second one has rows longer than a stored deflate block (65535 bytes)
    const unsigned sizes[][2] = {{1, 1}, {33, 17}, {25000, 3}};
    for (const auto &size : sizes) {
        std::vector<unsigned char> pixels = pattern(size[0], size[1]);
        std::vector<unsigned char> bytes;
        ASSERT_TRUE(writePng(size[0], size[1], pixels.data(), &bytes));
        DecodedImage image = readPngBytes(bytes);
        ASSERT_TRUE(image.ok);
        EXPECT_EQ(size[0], image.width);
        EXPECT_EQ(size[1], image.height);
        EXPECT_EQ(pixels, image.samples);
    }
}

TEST(PngCodecTest, readsBackThePaletteImagesItWrites) {
    std::vector<png_color> palette(256);
    for (unsigned i = 0; i < palette.size(); i++) {
        palette[i] = {(png_byte)i, (png_byte)(255 - i), (png_byte)(i * 7)};
    }
    const int colors[] = {1, 5, 256};
    for (int count : colors) {
        std::vector<unsigned char> indexes = pattern(33, 17);
        indexes.resize(33 * 17);
        std::vector<unsigned char> expected;
        for (unsigned char &index : indexes) {
            index = (unsigned char)(index % count);
            expected.push_back(palette[index].red);
            expected.push_back(palette[index].green);
            expected.push_back(palette[index].blue);
        }
        std::vector<unsigned char> bytes;
        ASSERT_TRUE(writePng(33, 17, indexes.data(), &bytes, palette.data(), count));
        DecodedImage image = readPngBytes(bytes);
        ASSERT_TRUE(image.ok) << count;
        EXPECT_EQ(PNG_COLOR_TYPE_PALETTE, image.colorType) << count;
        EXPECT_EQ(expected, image.samples) << count;
    }
}

TEST(PngCodecTest, rejectsPalettesWithoutColorsOrWithMoreThan256) {
    const std::vector<png_color> palette(257);
    const unsigned char indexes[4] = {0, 0, 0, 0};
    std::vector<unsigned char> bytes;
    EXPECT_FALSE(writePng(2, 2, indexes, &bytes, palette.data(), 0));
    EXPECT_FALSE(writePng(2, 2, indexes, &bytes, palette.data(), 257));
}

// Every chunk of a written file, the empty IEND among them, has its CRC (computed here bit by bit)
TEST(PngCodecTest, writesTheCrcOfEveryChunk) {
    std::vector<unsigned char> pixels = pattern(20, 10);
    std::vector<unsigned char> bytes;
    ASSERT_TRUE(writePng(20, 10, pixels.data(), &bytes));
    const unsigned char signature[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    ASSERT_GT(bytes.size(), sizeof(signature));
    EXPECT_TRUE(std::equal(signature, signature + sizeof(signature), bytes.begin()));
    size_t at = sizeof(signature);
    int chunks = 0;
    std::string last;
    while (at + 12 <= bytes.size()) {
        uint32_t length = (uint32_t)bytes[at] << 24 | bytes[at + 1] << 16 | bytes[at + 2] << 8 | bytes[at + 3];
        ASSERT_LE(at + 12 + length, bytes.size());
        uint32_t crc = 0xFFFFFFFFU;
        for (size_t i = at + 4; i < at + 8 + length; i++) {
            crc ^= bytes[i];
            for (int bit = 0; bit < 8; bit++) {
                crc = crc & 1U ? (crc >> 1) ^ 0xEDB88320U : crc >> 1;
            }
        }
        crc ^= 0xFFFFFFFFU;
        size_t tail = at + 8 + length;
        uint32_t stored = (uint32_t)bytes[tail] << 24 | bytes[tail + 1] << 16 | bytes[tail + 2] << 8 | bytes[tail + 3];
        last = std::string(bytes.begin() + (long)at + 4, bytes.begin() + (long)at + 8);
        EXPECT_EQ(crc, stored) << "chunk " << chunks << " " << last;
        at = tail + 4;
        chunks++;
    }
    EXPECT_EQ(bytes.size(), at);
    EXPECT_EQ("IEND", last);
}

TEST(PngCodecTest, rejectsAnEmptyImageForWriting) {
    std::vector<unsigned char> bytes;
    EXPECT_FALSE(writePng(0, 4, nullptr, &bytes));
}

TEST(PngCodecTest, jumpsBackOnFilesThatAreNotPngImages) {
    std::vector<unsigned char> text = {'n', 'o', 't', ' ', 'a', ' ', 'p', 'n', 'g'};
    EXPECT_FALSE(readPngBytes(text).ok);
    std::vector<unsigned char> pixels = pattern(40, 30);
    std::vector<unsigned char> bytes;
    ASSERT_TRUE(writePng(40, 30, pixels.data(), &bytes));
    // Cut in its image data, and with a damaged IDAT checksum
    std::vector<unsigned char> cut(bytes.begin(), bytes.begin() + (long)bytes.size() / 2);
    EXPECT_FALSE(readPngBytes(cut).ok);
    std::vector<unsigned char> damaged = bytes;
    damaged[damaged.size() / 2] ^= 0x55;
    EXPECT_FALSE(readPngBytes(damaged).ok);
}
