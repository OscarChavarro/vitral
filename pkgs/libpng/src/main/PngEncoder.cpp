// A PNG writer written for the least code: 8 bit RGB, non interlaced, every row with filter 0 (PNG specification,
// ISO/IEC 15948). The zlib stream inside the IDAT chunks has only stored deflate blocks (RFC 1950 and 1951): the file
// is as large as the image, but any PNG reader opens it. Each row goes out in its own IDAT chunk as it is given.
#include "png.h"
#include "PngStruct.h"
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

class PngEncoder {
public:
    PngEncoder();
    void setOutput(png_voidp output, png_rw_ptr write, png_flush_ptr flush);
    png_voidp getOutput() const;
    void setSize(png_uint_32 width, png_uint_32 height);
    void writeHeader(png_structp png);
    void writeRow(png_structp png, const png_byte *row);
    void writeEnd(png_structp png);

private:
    static const unsigned int MAXIMUM_STORED_BLOCK = 65535;
    static const unsigned char SIGNATURE[8];

    void writeChunk(png_structp png, const char *type, const unsigned char *data, size_t length);
    static void putUint32(unsigned char *bytes, png_uint_32 value);

    png_voidp output;
    png_rw_ptr write;
    png_flush_ptr flush;
    png_uint_32 width;
    png_uint_32 height;
    unsigned long adler;
};

const unsigned char PngEncoder::SIGNATURE[8] = {137, 'P', 'N', 'G', '\r', '\n', 26, '\n'};

PngEncoder::PngEncoder() : output(nullptr), write(nullptr), flush(nullptr), width(0), height(0), adler(1) {
}

void
PngEncoder::setOutput(png_voidp output, png_rw_ptr write, png_flush_ptr flush) {
    this->output = output;
    this->write = write;
    this->flush = flush;
}

png_voidp
PngEncoder::getOutput() const {
    return output;
}

void
PngEncoder::setSize(png_uint_32 width, png_uint_32 height) {
    this->width = width;
    this->height = height;
}

void
PngEncoder::putUint32(unsigned char *bytes, png_uint_32 value) {
    bytes[0] = (unsigned char)(value >> 24);
    bytes[1] = (unsigned char)(value >> 16);
    bytes[2] = (unsigned char)(value >> 8);
    bytes[3] = (unsigned char)value;
}

void
PngEncoder::writeChunk(png_structp png, const char *type, const unsigned char *data, size_t length) {
    unsigned char head[8];
    putUint32(head, (png_uint_32)length);
    memcpy(head + 4, type, 4);
    unsigned long crc = crc32(0, (const Bytef *)type, 4);
    // As in zlib, a null buffer would give the initial value instead
    if (length > 0) {
        crc = crc32(crc, data, (uInt)length);
    }
    unsigned char tail[4];
    putUint32(tail, (png_uint_32)crc);
    write(png, head, 8);
    if (length > 0) {
        write(png, (png_bytep)data, length);
    }
    write(png, tail, 4);
}

void
PngEncoder::writeHeader(png_structp png) {
    write(png, (png_bytep)SIGNATURE, sizeof(SIGNATURE));
    unsigned char header[13];
    putUint32(header, width);
    putUint32(header + 4, height);
    header[8] = 8;
    header[9] = PNG_COLOR_TYPE_RGB;
    header[10] = 0;
    header[11] = 0;
    header[12] = 0;
    writeChunk(png, "IHDR", header, sizeof(header));
    // The zlib header: deflate with a 32 KiB window, no dictionary, fastest level
    static const unsigned char zlibHeader[2] = {0x78, 0x01};
    writeChunk(png, "IDAT", zlibHeader, sizeof(zlibHeader));
}

// The filter byte and the row, as stored blocks
void
PngEncoder::writeRow(png_structp png, const png_byte *row) {
    size_t rowBytes = (size_t)width * 3 + 1;
    size_t blocks = (rowBytes + MAXIMUM_STORED_BLOCK - 1) / MAXIMUM_STORED_BLOCK;
    unsigned char *data = (unsigned char *)malloc(rowBytes + 5 * blocks);
    if (data == nullptr) {
        png->fail();
    }
    unsigned char *filtered = (unsigned char *)malloc(rowBytes);
    if (filtered == nullptr) {
        free(data);
        png->fail();
    }
    filtered[0] = 0;
    memcpy(filtered + 1, row, rowBytes - 1);
    adler = adler32(adler, filtered, (uInt)rowBytes);
    size_t size = 0;
    for (size_t done = 0; done < rowBytes;) {
        size_t length = rowBytes - done < MAXIMUM_STORED_BLOCK ? rowBytes - done : MAXIMUM_STORED_BLOCK;
        // Not the last block: a stored block of the length and its complement, least significant byte first
        data[size++] = 0;
        data[size++] = (unsigned char)length;
        data[size++] = (unsigned char)(length >> 8);
        data[size++] = (unsigned char)~length;
        data[size++] = (unsigned char)(~length >> 8);
        memcpy(data + size, filtered + done, length);
        size += length;
        done += length;
    }
    writeChunk(png, "IDAT", data, size);
    free(filtered);
    free(data);
}

// An empty last stored block, the Adler-32 of the filtered rows, and the end chunk
void
PngEncoder::writeEnd(png_structp png) {
    unsigned char end[9] = {1, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0};
    putUint32(end + 5, (png_uint_32)adler);
    writeChunk(png, "IDAT", end, sizeof(end));
    writeChunk(png, "IEND", nullptr, 0);
    if (flush != nullptr) {
        flush(png);
    }
}

png_struct_def::~png_struct_def() {
    delete encoder;
}

PngEncoder *
png_struct_def::getEncoder() {
    return encoder;
}

void
png_struct_def::setEncoder(PngEncoder *encoder) {
    delete this->encoder;
    this->encoder = encoder;
}

png_structp
png_create_write_struct(const char *, png_voidp, png_error_ptr, png_error_ptr) {
    png_structp png = new png_struct_def();
    png->setEncoder(new PngEncoder());
    return png;
}

void
png_destroy_write_struct(png_structpp png, png_infopp info) {
    if (info != nullptr) {
        delete *info;
        *info = nullptr;
    }
    if (png != nullptr) {
        delete *png;
        *png = nullptr;
    }
}

void
png_set_write_fn(png_structp png, png_voidp io_ptr, png_rw_ptr write_fn, png_flush_ptr flush_fn) {
    png->getEncoder()->setOutput(io_ptr, write_fn, flush_fn);
}

png_voidp
png_get_io_ptr(png_structp png) {
    return png->getEncoder()->getOutput();
}

void
png_set_IHDR(png_structp png, png_infop, png_uint_32 width, png_uint_32 height, int bit_depth, int color_type,
             int interlace_method, int, int) {
    if (width == 0 || height == 0 || bit_depth != 8 || color_type != PNG_COLOR_TYPE_RGB ||
        interlace_method != PNG_INTERLACE_NONE) {
        png->fail();
    }
    png->getEncoder()->setSize(width, height);
}

void
png_write_info(png_structp png, png_infop) {
    png->getEncoder()->writeHeader(png);
}

void
png_write_row(png_structp png, png_bytep row) {
    png->getEncoder()->writeRow(png, row);
}

void
png_write_end(png_structp png, png_infop) {
    png->getEncoder()->writeEnd(png);
}
