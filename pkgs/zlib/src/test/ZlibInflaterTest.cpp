// Host tests of Vitral's own zlib: the checksums, the three kinds of deflate block, gzip framing read in small
// pieces, and broken streams.
#include <gtest/gtest.h>
#include <zlib.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

// "VITRAL zlib test vector" in a stored block, then with the fixed Huffman codes (Python's zlib)
const unsigned char STORED[] = {0x78, 0x01, 0x01, 0x17, 0x00, 0xe8, 0xff, 0x56, 0x49, 0x54, 0x52, 0x41,
                                0x4c, 0x20, 0x7a, 0x6c, 0x69, 0x62, 0x20, 0x74, 0x65, 0x73, 0x74, 0x20,
                                0x76, 0x65, 0x63, 0x74, 0x6f, 0x72, 0x5c, 0x48, 0x08, 0x37};
const unsigned char FIXED[] = {0x78, 0x01, 0x0b, 0xf3, 0x0c, 0x09, 0x72, 0xf4, 0x51, 0xa8, 0xca,
                               0xc9, 0x4c, 0x52, 0x28, 0x49, 0x2d, 0x2e, 0x51, 0x28, 0x4b, 0x4d,
                               0x2e, 0xc9, 0x2f, 0x02, 0x00, 0x5c, 0x48, 0x08, 0x37};
const char VECTOR_TEXT[] = "VITRAL zlib test vector";

// dynamicText() with dynamic Huffman codes (Python's zlib, level 9)
const unsigned char DYNAMIC[] = {
    0x78, 0xda, 0xed, 0xd4, 0xbb, 0x0d, 0xc2, 0x50, 0x10, 0x05, 0xd1, 0x9c, 0x2a, 0x5e, 0x09, 0xec, 0x2e, 0xdf,
    0x0e, 0x68, 0xc3, 0x18, 0x5b, 0x58, 0xf8, 0x93, 0x40, 0x40, 0xf7, 0x88, 0x0e, 0xa6, 0x80, 0xc9, 0x6f, 0x74,
    0x74, 0x35, 0xf3, 0xb4, 0x0e, 0x6d, 0xdf, 0xb6, 0xb1, 0xbd, 0x9f, 0x43, 0x7b, 0x7c, 0xd7, 0x6e, 0x99, 0xfa,
    0x76, 0xfb, 0x8c, 0xe3, 0xd2, 0xad, 0xed, 0x3e, 0x6f, 0xfd, 0x6b, 0x37, 0xff, 0x37, 0x01, 0x36, 0x09, 0x36,
    0x05, 0x36, 0x07, 0xb0, 0x39, 0x82, 0xcd, 0x09, 0x6c, 0xce, 0x60, 0x73, 0x01, 0x9b, 0x2b, 0x31, 0x44, 0xd0,
    0x44, 0x3a, 0x08, 0x75, 0x10, 0xeb, 0x20, 0xd8, 0x41, 0xb4, 0x83, 0x70, 0x07, 0xf1, 0x0e, 0x02, 0x1e, 0x44,
    0x3c, 0x89, 0x78, 0xa2, 0x6f, 0x13, 0xf1, 0x24, 0xe2, 0x49, 0xc4, 0x93, 0x88, 0x27, 0x11, 0x4f, 0x22, 0x9e,
    0x44, 0x3c, 0x89, 0x78, 0x11, 0xf1, 0x22, 0xe2, 0x85, 0x72, 0x42, 0xc4, 0x8b, 0x88, 0x17, 0x11, 0x2f, 0x22,
    0x6e, 0x4e, 0xcd, 0xa9, 0x39, 0x35, 0xa7, 0xe6, 0xd4, 0x9c, 0x9a, 0x53, 0x73, 0x6a, 0x4e, 0xcd, 0xa9, 0x39,
    0x35, 0xa7, 0xe6, 0xd4, 0x9c, 0x9a, 0x53, 0x73, 0x6a, 0x4e, 0xcd, 0xa9, 0x39, 0x35, 0xa7, 0xe6, 0xd4, 0x9c,
    0x9a, 0x53, 0x9e, 0xd3, 0x1f, 0xf1, 0x47, 0xd4, 0x37};

std::string dynamicText() {
    std::string text;
    char line[64];
    for (int i = 0; i < 200; i++) {
        std::snprintf(line, sizeof(line), "line %d of the dynamic Huffman block\n", i % 37);
        text += line;
    }
    return text;
}

std::vector<unsigned char> readFile(const std::string &path) {
    std::vector<unsigned char> bytes;
    std::FILE *file = std::fopen(path.c_str(), "rb");
    if (file == nullptr) {
        return bytes;
    }
    unsigned char buffer[4096];
    size_t count;
    while ((count = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
        bytes.insert(bytes.end(), buffer, buffer + count);
    }
    std::fclose(file);
    return bytes;
}

std::string uncompressed(const unsigned char *source, size_t size, int *status) {
    std::vector<unsigned char> output(16384);
    uLongf length = output.size();
    *status = uncompress(output.data(), &length, source, size);
    return std::string(output.begin(), output.begin() + (long)length);
}

// Inflates with input and output given `piece` bytes at a time
std::string inflateInPieces(const std::vector<unsigned char> &input, int windowBits, size_t piece, int *status) {
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    EXPECT_EQ(Z_OK, inflateInit2(&stream, windowBits));
    std::string output;
    size_t offset = 0;
    unsigned char buffer[4096];
    *status = Z_OK;
    while (*status == Z_OK) {
        size_t available = input.size() - offset < piece ? input.size() - offset : piece;
        stream.next_in = input.data() + offset;
        stream.avail_in = (uInt)available;
        stream.next_out = buffer;
        stream.avail_out = (uInt)(piece < sizeof(buffer) ? piece : sizeof(buffer));
        uInt before = stream.avail_out;
        *status = inflate(&stream, Z_NO_FLUSH);
        output.append((const char *)buffer, before - stream.avail_out);
        offset += available - stream.avail_in;
        if (*status == Z_OK && available == 0 && stream.avail_out != 0) {
            break;
        }
    }
    inflateEnd(&stream);
    return output;
}

}

TEST(ZlibInflaterTest, checksumsOfTheStandardCheckString) {
    const Bytef *check = (const Bytef *)"123456789";
    EXPECT_EQ(0xCBF43926UL, crc32(0, check, 9));
    EXPECT_EQ(0x091E01DEUL, adler32(1, check, 9));
    // In two calls, as a stream is checked
    EXPECT_EQ(0xCBF43926UL, crc32(crc32(0, check, 4), check + 4, 5));
    EXPECT_EQ(0x091E01DEUL, adler32(adler32(1, check, 4), check + 4, 5));
}

TEST(ZlibInflaterTest, uncompressesTheThreeKindsOfBlock) {
    int status;
    EXPECT_EQ(VECTOR_TEXT, uncompressed(STORED, sizeof(STORED), &status));
    EXPECT_EQ(Z_OK, status);
    EXPECT_EQ(VECTOR_TEXT, uncompressed(FIXED, sizeof(FIXED), &status));
    EXPECT_EQ(Z_OK, status);
    std::string text = uncompressed(DYNAMIC, sizeof(DYNAMIC), &status);
    EXPECT_EQ(Z_OK, status);
    EXPECT_EQ(dynamicText(), text);
}

TEST(ZlibInflaterTest, inflatesZlibStreamsOneByteAtATime) {
    int status;
    std::vector<unsigned char> input(DYNAMIC, DYNAMIC + sizeof(DYNAMIC));
    EXPECT_EQ(dynamicText(), inflateInPieces(input, MAX_WBITS, 1, &status));
    EXPECT_EQ(Z_STREAM_END, status);
}

TEST(ZlibInflaterTest, inflatesAGzipFileAsItsPlainCopy) {
    std::string root = VITRAL_REPOSITORY_ROOT;
    std::vector<unsigned char> gzip = readFile(root + "/etc/geometry/vrml/earth.wrl.gz");
    std::vector<unsigned char> plain = readFile(root + "/etc/geometry/vrml/earth.wrl");
    ASSERT_FALSE(gzip.empty());
    ASSERT_FALSE(plain.empty());
    size_t pieces[] = {1, 7, 512, 1 << 20};
    for (size_t piece : pieces) {
        int status;
        std::string text = inflateInPieces(gzip, MAX_WBITS + 16, piece, &status);
        EXPECT_EQ(Z_STREAM_END, status) << "pieces of " << piece;
        EXPECT_EQ(std::string(plain.begin(), plain.end()), text) << "pieces of " << piece;
    }
}

TEST(ZlibInflaterTest, inflateResetReadsASecondStream) {
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    ASSERT_EQ(Z_OK, inflateInit2(&stream, MAX_WBITS));
    for (int round = 0; round < 2; round++) {
        unsigned char buffer[64];
        stream.next_in = FIXED;
        stream.avail_in = sizeof(FIXED);
        stream.next_out = buffer;
        stream.avail_out = sizeof(buffer);
        EXPECT_EQ(Z_STREAM_END, inflate(&stream, Z_FINISH));
        EXPECT_EQ(std::string(VECTOR_TEXT), std::string((const char *)buffer, sizeof(buffer) - stream.avail_out));
        EXPECT_EQ(Z_OK, inflateReset(&stream));
    }
    EXPECT_EQ(Z_OK, inflateEnd(&stream));
}

TEST(ZlibInflaterTest, reportsBrokenStreams) {
    int status;
    // A wrong Adler-32
    std::vector<unsigned char> wrongCheck(STORED, STORED + sizeof(STORED));
    wrongCheck.back() ^= 1;
    uncompressed(wrongCheck.data(), wrongCheck.size(), &status);
    EXPECT_EQ(Z_DATA_ERROR, status);
    // A reserved block type
    std::vector<unsigned char> reserved(FIXED, FIXED + sizeof(FIXED));
    reserved[2] = 0x07;
    uncompressed(reserved.data(), reserved.size(), &status);
    EXPECT_EQ(Z_DATA_ERROR, status);
    // Cut short: the output has room left, so the input is what is missing
    uncompressed(DYNAMIC, sizeof(DYNAMIC) / 2, &status);
    EXPECT_EQ(Z_DATA_ERROR, status);
    // Not a zlib header
    unsigned char text[] = "plain text";
    uncompressed(text, sizeof(text), &status);
    EXPECT_EQ(Z_DATA_ERROR, status);
}

TEST(ZlibInflaterTest, fullOutputIsABufferError) {
    std::vector<unsigned char> output(10);
    uLongf length = output.size();
    EXPECT_EQ(Z_BUF_ERROR, uncompress(output.data(), &length, DYNAMIC, sizeof(DYNAMIC)));
}

TEST(ZlibInflaterTest, inflatesDeflateDataWithoutFraming) {
    // FIXED without its header and its checksum
    std::vector<unsigned char> input(FIXED + 2, FIXED + sizeof(FIXED) - 4);
    size_t pieces[] = {1, 512};
    for (size_t piece : pieces) {
        int status;
        EXPECT_EQ(VECTOR_TEXT, inflateInPieces(input, -MAX_WBITS, piece, &status));
        EXPECT_EQ(Z_STREAM_END, status);
    }
}

TEST(ZlibInflaterTest, asksForTheDictionaryOfAZlibStream) {
    // "hello world hello world" with the dictionary "world hello" (Java's Deflater)
    const unsigned char input[] = {120, 187, 26, 131, 4, 93, 3, 19, 10, 229, 8, 1, 8, 27, 0, 105, 231, 8, 217};
    const Bytef *dictionary = (const Bytef *)"world hello";
    unsigned char buffer[64];
    z_stream stream;
    std::memset(&stream, 0, sizeof(stream));
    ASSERT_EQ(Z_OK, inflateInit2(&stream, MAX_WBITS));
    stream.next_in = input;
    stream.avail_in = sizeof(input);
    stream.next_out = buffer;
    stream.avail_out = sizeof(buffer);
    EXPECT_EQ(Z_STREAM_ERROR, inflateSetDictionary(&stream, dictionary, 11));
    EXPECT_EQ(Z_NEED_DICT, inflate(&stream, Z_NO_FLUSH));
    EXPECT_EQ(adler32(1, dictionary, 11), stream.adler);
    EXPECT_EQ(Z_DATA_ERROR, inflateSetDictionary(&stream, dictionary, 5));
    EXPECT_EQ(Z_OK, inflateSetDictionary(&stream, dictionary, 11));
    EXPECT_EQ(Z_STREAM_END, inflate(&stream, Z_NO_FLUSH));
    EXPECT_EQ("hello world hello world", std::string((const char *)buffer, stream.total_out));
    EXPECT_EQ(Z_OK, inflateEnd(&stream));
}
