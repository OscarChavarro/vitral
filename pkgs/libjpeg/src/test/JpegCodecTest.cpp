// Host tests of Vitral's own libjpeg, through the calls ImagePersistence makes: the decoded samples of the etc/
// images against the ones the system's libjpeg gives, the writer read back by the reader, and files it can not read.
#include <gtest/gtest.h>
#include <jpeglib.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

struct DecodedImage {
    unsigned width;
    unsigned height;
    int components;
    std::vector<unsigned char> samples;
};

uint64_t hashOf(const std::vector<unsigned char> &bytes) {
    uint64_t hash = 0xcbf29ce484222325ULL;
    for (unsigned char byte : bytes) {
        hash = (hash ^ byte) * 0x100000001b3ULL;
    }
    return hash;
}

DecodedImage readJpeg(std::FILE *file) {
    DecodedImage image = {0, 0, 0, std::vector<unsigned char>()};
    jpeg_decompress_struct cinfo;
    jpeg_error_mgr err;
    cinfo.err = jpeg_std_error(&err);
    jpeg_create_decompress(&cinfo);
    jpeg_stdio_src(&cinfo, file);
    jpeg_read_header(&cinfo, TRUE);
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);
    image.width = cinfo.output_width;
    image.height = cinfo.output_height;
    image.components = cinfo.output_components;
    std::vector<unsigned char> row((size_t)image.width * 3 + 1);
    for (unsigned y = 0; y < image.height; y++) {
        JSAMPROW rows[1] = {row.data()};
        if (jpeg_read_scanlines(&cinfo, rows, 1) != 1) {
            break;
        }
        image.samples.insert(image.samples.end(), row.begin(), row.begin() + (long)image.width * image.components);
    }
    // Nothing more is given past the last row
    JSAMPROW rows[1] = {row.data()};
    EXPECT_EQ(0U, jpeg_read_scanlines(&cinfo, rows, 1));
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    return image;
}

DecodedImage readJpegBytes(const std::vector<unsigned char> &bytes) {
    std::FILE *file = std::tmpfile();
    if (file == nullptr) {
        return DecodedImage{0, 0, 0, std::vector<unsigned char>()};
    }
    std::fwrite(bytes.data(), 1, bytes.size(), file);
    std::rewind(file);
    DecodedImage image = readJpeg(file);
    std::fclose(file);
    return image;
}

std::vector<unsigned char> writeJpeg(unsigned width, unsigned height, const std::vector<unsigned char> &pixels,
                                     int quality) {
    std::vector<unsigned char> bytes;
    std::FILE *file = std::tmpfile();
    if (file == nullptr) {
        return bytes;
    }
    jpeg_compress_struct cinfo;
    jpeg_error_mgr err;
    cinfo.err = jpeg_std_error(&err);
    jpeg_create_compress(&cinfo);
    jpeg_stdio_dest(&cinfo, file);
    cinfo.image_width = width;
    cinfo.image_height = height;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);
    for (unsigned y = 0; y < height; y++) {
        JSAMPROW rows[1] = {const_cast<JSAMPROW>(pixels.data() + (size_t)y * width * 3)};
        jpeg_write_scanlines(&cinfo, rows, 1);
    }
    jpeg_finish_compress(&cinfo);
    jpeg_destroy_compress(&cinfo);
    long size = std::ftell(file);
    std::rewind(file);
    bytes.resize(size > 0 ? (size_t)size : 0);
    if (!bytes.empty() && std::fread(bytes.data(), 1, bytes.size(), file) != bytes.size()) {
        bytes.clear();
    }
    std::fclose(file);
    return bytes;
}

// Smooth colors with some edges, as a photograph has
std::vector<unsigned char> picture(unsigned width, unsigned height) {
    std::vector<unsigned char> pixels((size_t)width * height * 3);
    for (unsigned y = 0; y < height; y++) {
        for (unsigned x = 0; x < width; x++) {
            unsigned char *pixel = &pixels[((size_t)y * width + x) * 3];
            pixel[0] = (unsigned char)(128 + 100 * std::sin(x * 0.05));
            pixel[1] = (unsigned char)(255 * y / (height > 1 ? height - 1 : 1));
            pixel[2] = (unsigned char)((x / 16 + y / 16) % 2 == 0 ? 200 : 60);
        }
    }
    return pixels;
}

double psnr(const std::vector<unsigned char> &a, const std::vector<unsigned char> &b) {
    double sum = 0.0;
    for (size_t i = 0; i < a.size(); i++) {
        double difference = (double)a[i] - b[i];
        sum += difference * difference;
    }
    return sum == 0.0 ? 99.0 : 10.0 * std::log10(255.0 * 255.0 * a.size() / sum);
}

struct ExpectedImage {
    const char *path;
    unsigned width;
    unsigned height;
    uint64_t hash;
};

}

// The hashes are those of the samples the system's libjpeg (libjpeg-turbo, default settings) gives. All are 4:2:0
// but fire1Pattern.jpg, which is 4:4:4.
TEST(JpegCodecTest, decodesAsLibjpegDoes) {
    const ExpectedImage expected[] = {
        {"cubemaps/dorise1/entorno0.jpg", 512, 512, 0x874350cba87d2a13ULL},
        {"cubemaps/dorise1/entorno1.jpg", 512, 512, 0xc2ffea30ead3a3f7ULL},
        {"cubemaps/dorise1/entorno2.jpg", 512, 512, 0x8696e41248ff8f03ULL},
        {"cubemaps/dorise1/entorno3.jpg", 512, 512, 0x7994068c485f4be2ULL},
        {"cubemaps/dorise1/entorno4.jpg", 512, 512, 0x400ca3d47c782fa6ULL},
        {"cubemaps/dorise1/entorno5.jpg", 512, 512, 0x1c938150bbe295d9ULL},
        {"geometry/render.jpg", 320, 240, 0x32c9e599493feafaULL},
        {"md2/samourai.jpg", 256, 256, 0x04f98efc85941f4bULL},
        {"textureTiles/coloredPattern.jpg", 179, 164, 0x5df9ac1b87ad48bfULL},
        {"textureTiles/fire1Pattern.jpg", 128, 128, 0xc9a3232aa0b870c4ULL},
        {"textureTiles/purplePattern.jpg", 85, 118, 0xca4767080f95a7e2ULL},
        {"textureTiles/zelenaRosePattern.jpg", 150, 130, 0x65195a5073378a8fULL},
    };
    for (const ExpectedImage &image : expected) {
        std::string path = std::string(VITRAL_REPOSITORY_ROOT) + "/etc/" + image.path;
        std::FILE *file = std::fopen(path.c_str(), "rb");
        ASSERT_NE(nullptr, file) << path;
        DecodedImage decoded = readJpeg(file);
        std::fclose(file);
        EXPECT_EQ(image.width, decoded.width) << path;
        EXPECT_EQ(image.height, decoded.height) << path;
        EXPECT_EQ(3, decoded.components) << path;
        EXPECT_EQ(image.hash, hashOf(decoded.samples)) << path;
    }
}

TEST(JpegCodecTest, readsBackWhatItWrites) {
    // Sizes that are not multiples of the 8 x 8 blocks among them
    const unsigned sizes[][2] = {{1, 1}, {33, 17}, {101, 77}, {256, 64}};
    for (const auto &size : sizes) {
        std::vector<unsigned char> pixels = picture(size[0], size[1]);
        std::vector<unsigned char> low = writeJpeg(size[0], size[1], pixels, 30);
        std::vector<unsigned char> high = writeJpeg(size[0], size[1], pixels, 95);
        ASSERT_FALSE(low.empty());
        DecodedImage image = readJpegBytes(high);
        ASSERT_EQ(size[0], image.width);
        ASSERT_EQ(size[1], image.height);
        ASSERT_EQ(pixels.size(), image.samples.size());
        EXPECT_GT(psnr(pixels, image.samples), 35.0) << size[0] << " x " << size[1];
        DecodedImage coarse = readJpegBytes(low);
        ASSERT_EQ(pixels.size(), coarse.samples.size());
        EXPECT_GT(psnr(pixels, coarse.samples), 25.0) << size[0] << " x " << size[1];
        // A lower quality gives a smaller file
        if (size[0] * size[1] > 64) {
            EXPECT_LT(low.size(), high.size());
        }
    }
}

TEST(JpegCodecTest, givesAnEmptyImageForWhatItCanNotRead) {
    std::vector<unsigned char> text = {'n', 'o', 't', ' ', 'a', ' ', 'j', 'p', 'e', 'g'};
    DecodedImage image = readJpegBytes(text);
    EXPECT_EQ(0U, image.width);
    EXPECT_EQ(0U, image.height);
    // A progressive frame header
    std::vector<unsigned char> progressive = {0xFF, 0xD8, 0xFF, 0xC2, 0x00, 0x11, 0x08, 0x00, 0x10, 0x00, 0x10,
                                              0x03, 0x01, 0x22, 0x00, 0x02, 0x11, 0x01, 0x03, 0x11, 0x01, 0xFF, 0xD9};
    image = readJpegBytes(progressive);
    EXPECT_EQ(0U, image.width);
    // Cut short, in the headers and in the entropy coded data: the rows that are there, without a crash
    std::vector<unsigned char> bytes = writeJpeg(64, 64, picture(64, 64), 75);
    std::vector<unsigned char> headers(bytes.begin(), bytes.begin() + 100);
    image = readJpegBytes(headers);
    EXPECT_EQ(0U, image.width);
    size_t scan = 0;
    for (size_t i = 0; i + 1 < bytes.size() && scan == 0; i++) {
        if (bytes[i] == 0xFF && bytes[i + 1] == 0xDA) {
            scan = i;
        }
    }
    ASSERT_GT(scan, 0U);
    // The scan header is 14 bytes long: some entropy coded data is kept
    std::vector<unsigned char> entropy(bytes.begin(), bytes.begin() + (long)scan + 14 + 40);
    image = readJpegBytes(entropy);
    EXPECT_EQ(64U * 64U * 3U, image.samples.size());
}
