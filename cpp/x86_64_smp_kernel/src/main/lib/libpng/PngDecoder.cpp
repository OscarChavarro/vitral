// A PNG reader written for the least code: it reads what Vitral uses today, 8 bit, non interlaced gray, RGB and
// RGBA images (PNG specification, ISO/IEC 15948), and rejects the rest. Ancillary chunks are skipped and chunk CRCs
// are not checked (the zlib stream has its own checksum). The image data is inflated by the kernel's zlib.
#include "png.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

class PngDecoder {
public:
    PngDecoder();
    ~PngDecoder();
    bool decode(const unsigned char *data, size_t size);
    png_uint_32 getWidth() const;
    png_uint_32 getHeight() const;
    png_byte getColorType() const;
    int getChannels() const;
    const unsigned char *getPixels() const;

private:
    PngDecoder(const PngDecoder &other);
    PngDecoder &operator=(const PngDecoder &other);
    bool readHeader(const unsigned char *chunk, png_uint_32 length);
    bool unfilter(const unsigned char *filtered);
    static png_uint_32 readUint32(const unsigned char *bytes);
    static int paeth(int left, int up, int upLeft);

    static const unsigned char SIGNATURE[8];
    static const size_t MAXIMUM_IMAGE_BYTES = (size_t)1 << 28;

    png_uint_32 width;
    png_uint_32 height;
    png_byte colorType;
    int channels;
    unsigned char *pixels;
};

const unsigned char PngDecoder::SIGNATURE[8] = {137, 'P', 'N', 'G', '\r', '\n', 26, '\n'};

PngDecoder::PngDecoder() : width(0), height(0), colorType(0), channels(0), pixels(nullptr) {
}

PngDecoder::~PngDecoder() {
    free(pixels);
}

png_uint_32
PngDecoder::getWidth() const {
    return width;
}

png_uint_32
PngDecoder::getHeight() const {
    return height;
}

png_byte
PngDecoder::getColorType() const {
    return colorType;
}

int
PngDecoder::getChannels() const {
    return channels;
}

const unsigned char *
PngDecoder::getPixels() const {
    return pixels;
}

png_uint_32
PngDecoder::readUint32(const unsigned char *bytes) {
    return (png_uint_32)bytes[0] << 24 | (png_uint_32)bytes[1] << 16 | (png_uint_32)bytes[2] << 8 | bytes[3];
}

bool
PngDecoder::readHeader(const unsigned char *chunk, png_uint_32 length) {
    if (length != 13) {
        return false;
    }
    width = readUint32(chunk);
    height = readUint32(chunk + 4);
    colorType = chunk[9];
    channels = colorType == PNG_COLOR_TYPE_GRAY ? 1 : colorType == PNG_COLOR_TYPE_RGB ? 3 :
               colorType == PNG_COLOR_TYPE_RGB_ALPHA ? 4 : 0;
    bool supported = chunk[8] == 8 && channels != 0 && chunk[10] == 0 && chunk[11] == 0 && chunk[12] == 0;
    return supported && width != 0 && height != 0 && width <= MAXIMUM_IMAGE_BYTES / height / (size_t)(channels + 1);
}

bool
PngDecoder::decode(const unsigned char *data, size_t size) {
    if (size < sizeof(SIGNATURE) || memcmp(data, SIGNATURE, sizeof(SIGNATURE)) != 0) {
        return false;
    }
    unsigned char *compressed = nullptr;
    size_t compressedSize = 0;
    bool headerRead = false;
    bool ended = false;
    size_t position = sizeof(SIGNATURE);
    while (!ended && size - position >= 12) {
        png_uint_32 length = readUint32(data + position);
        const unsigned char *type = data + position + 4;
        const unsigned char *chunk = data + position + 8;
        bool isHeader = memcmp(type, "IHDR", 4) == 0;
        if (length > size - position - 12 || isHeader == headerRead) {
            break;
        }
        bool valid = true;
        if (isHeader) {
            valid = headerRead = readHeader(chunk, length);
        } else if (memcmp(type, "IDAT", 4) == 0) {
            unsigned char *grown = (unsigned char *)realloc(compressed, compressedSize + length);
            valid = grown != nullptr;
            if (valid) {
                compressed = grown;
                memcpy(compressed + compressedSize, chunk, length);
                compressedSize += length;
            }
        } else if (memcmp(type, "IEND", 4) == 0) {
            ended = true;
        } else {
            valid = (type[0] & 0x20) != 0;
        }
        if (!valid) {
            break;
        }
        position += 12 + (size_t)length;
    }
    bool decoded = false;
    if (ended && compressed != nullptr) {
        size_t filteredSize = (size_t)height * ((size_t)width * channels + 1);
        unsigned char *filtered = (unsigned char *)malloc(filteredSize);
        uLongf inflatedSize = filteredSize;
        decoded = filtered != nullptr && uncompress(filtered, &inflatedSize, compressed, compressedSize) == Z_OK &&
                  inflatedSize == filteredSize && unfilter(filtered);
        free(filtered);
    }
    free(compressed);
    return decoded;
}

int
PngDecoder::paeth(int left, int up, int upLeft) {
    int estimate = left + up - upLeft;
    int toLeft = estimate > left ? estimate - left : left - estimate;
    int toUp = estimate > up ? estimate - up : up - estimate;
    int toUpLeft = estimate > upLeft ? estimate - upLeft : upLeft - estimate;
    if (toLeft <= toUp && toLeft <= toUpLeft) {
        return left;
    }
    return toUp <= toUpLeft ? up : upLeft;
}

// Each row starts with its filter type; a filter predicts each byte from the byte of the previous pixel (left), the
// byte above (up) and the byte above the previous pixel (upLeft), which are 0 outside the image.
bool
PngDecoder::unfilter(const unsigned char *filtered) {
    size_t rowBytes = (size_t)width * channels;
    free(pixels);
    pixels = (unsigned char *)malloc(rowBytes * height);
    if (pixels == nullptr) {
        return false;
    }
    for (png_uint_32 y = 0; y < height; y++) {
        const unsigned char *source = filtered + (size_t)y * (rowBytes + 1);
        unsigned char *row = pixels + (size_t)y * rowBytes;
        const unsigned char *previous = y == 0 ? nullptr : row - rowBytes;
        int filter = *source++;
        if (filter > 4) {
            return false;
        }
        for (size_t x = 0; x < rowBytes; x++) {
            int left = x >= (size_t)channels ? row[x - channels] : 0;
            int up = previous != nullptr ? previous[x] : 0;
            int upLeft = previous != nullptr && x >= (size_t)channels ? previous[x - channels] : 0;
            int prediction = filter == 1 ? left : filter == 2 ? up : filter == 3 ? (left + up) / 2 :
                             filter == 4 ? paeth(left, up, upLeft) : 0;
            row[x] = (unsigned char)(source[x] + prediction);
        }
    }
    return true;
}

struct png_struct_def {
public:
    png_struct_def();
    void **getJumpBuffer();
    void setFile(FILE *file);
    bool readInfo();
    const PngDecoder &getDecoder() const;
    void setChannels(int channels);
    void readImage(png_bytepp rows) const;

private:
    static const size_t MAXIMUM_FILE_BYTES = (size_t)1 << 28;

    void *jump[5];
    FILE *file;
    PngDecoder decoder;
    int channels;
};

struct png_info_def {
};

png_struct_def::png_struct_def() : file(nullptr), channels(3) {
}

void **
png_struct_def::getJumpBuffer() {
    return jump;
}

void
png_struct_def::setFile(FILE *file) {
    this->file = file;
}

const PngDecoder &
png_struct_def::getDecoder() const {
    return decoder;
}

void
png_struct_def::setChannels(int channels) {
    this->channels = channels;
}

bool
png_struct_def::readInfo() {
    size_t size = 0;
    size_t capacity = 4096;
    unsigned char *data = (unsigned char *)malloc(capacity);
    while (data != nullptr && file != nullptr) {
        if (size == capacity) {
            unsigned char *grown = capacity < MAXIMUM_FILE_BYTES ? (unsigned char *)realloc(data, capacity * 2) :
                                   nullptr;
            if (grown == nullptr) {
                free(data);
                data = nullptr;
                break;
            }
            data = grown;
            capacity *= 2;
        }
        size_t count = fread(data + size, 1, capacity - size, file);
        if (count == 0) {
            break;
        }
        size += count;
    }
    bool decoded = data != nullptr && !ferror(file) && decoder.decode(data, size);
    free(data);
    if (decoded) {
        channels = decoder.getChannels() == 4 ? 4 : 3;
    }
    return decoded;
}

// Rows are written with three channels, or four with the alpha of the image or an opaque filler; gray is expanded.
void
png_struct_def::readImage(png_bytepp rows) const {
    const unsigned char *source = decoder.getPixels();
    int sourceChannels = decoder.getChannels();
    for (png_uint_32 y = 0; y < decoder.getHeight(); y++) {
        unsigned char *row = rows[y];
        for (png_uint_32 x = 0; x < decoder.getWidth(); x++) {
            row[0] = source[0];
            row[1] = source[sourceChannels == 1 ? 0 : 1];
            row[2] = source[sourceChannels == 1 ? 0 : 2];
            if (channels == 4) {
                row[3] = sourceChannels == 4 ? source[3] : 255;
            }
            row += channels;
            source += sourceChannels;
        }
    }
}

void **
png_get_jump_buffer(png_structp png) {
    return png->getJumpBuffer();
}

png_structp
png_create_read_struct(const char *, png_voidp, png_error_ptr, png_error_ptr) {
    return new png_struct_def();
}

png_infop
png_create_info_struct(png_structp png) {
    return png != nullptr ? new png_info_def() : nullptr;
}

void
png_destroy_read_struct(png_structp *png, png_infop *info, png_infop *endInfo) {
    if (info != nullptr) {
        delete *info;
        *info = nullptr;
    }
    if (endInfo != nullptr) {
        delete *endInfo;
        *endInfo = nullptr;
    }
    if (png != nullptr) {
        delete *png;
        *png = nullptr;
    }
}

void
png_init_io(png_structp png, FILE *file) {
    png->setFile(file);
}

void
png_read_info(png_structp png, png_infop) {
    if (!png->readInfo()) {
        __builtin_longjmp(png->getJumpBuffer(), 1);
    }
}

png_uint_32
png_get_image_width(png_structp png, png_infop) {
    return png->getDecoder().getWidth();
}

png_uint_32
png_get_image_height(png_structp png, png_infop) {
    return png->getDecoder().getHeight();
}

png_byte
png_get_color_type(png_structp png, png_infop) {
    return png->getDecoder().getColorType();
}

png_byte
png_get_bit_depth(png_structp, png_infop) {
    return 8;
}

png_uint_32
png_get_valid(png_structp, png_infop, png_uint_32) {
    return 0;
}

void
png_set_strip_16(png_structp) {
}

void
png_set_palette_to_rgb(png_structp) {
}

void
png_set_expand_gray_1_2_4_to_8(png_structp) {
}

void
png_set_tRNS_to_alpha(png_structp) {
}

void
png_set_gray_to_rgb(png_structp) {
}

void
png_set_strip_alpha(png_structp png) {
    png->setChannels(3);
}

void
png_set_filler(png_structp png, png_uint_32, int) {
    png->setChannels(4);
}

void
png_read_update_info(png_structp, png_infop) {
}

void
png_read_image(png_structp png, png_bytepp rows) {
    png->readImage(rows);
}
