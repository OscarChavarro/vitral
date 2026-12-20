#ifndef __VITRAL_LIBPNG_PNG_STRUCT__
#define __VITRAL_LIBPNG_PNG_STRUCT__

// The state behind png_structp, for the reader (PngDecoder.cpp) and the writer (PngEncoder.cpp).
#include "png.h"

class PngDecoder {
  private:
    PngDecoder(const PngDecoder &other);
    PngDecoder &operator=(const PngDecoder &other);
    bool readHeader(const unsigned char *chunk, png_uint_32 length);
    bool readPalette(const unsigned char *chunk, png_uint_32 length);
    bool unfilter(const unsigned char *filtered);
    static png_uint_32 readUint32(const unsigned char *bytes);
    static int paeth(int left, int up, int upLeft);

    static const unsigned char SIGNATURE[8];
    static const size_t MAXIMUM_IMAGE_BYTES = (size_t)1 << 28;

    png_uint_32 width;
    png_uint_32 height;
    png_byte colorType;
    int channels;
    unsigned char palette[3 * 256];
    int paletteColors;
    unsigned char *pixels;

  public:
    PngDecoder();
    ~PngDecoder();
    bool decode(const unsigned char *data, size_t size);
    png_uint_32 getWidth() const;
    png_uint_32 getHeight() const;
    png_byte getColorType() const;
    int getChannels() const;
    const unsigned char *getPixels() const;
    const unsigned char *getPalette() const;
};

class PngEncoder;

struct png_struct_def {
public:
    png_struct_def();
    ~png_struct_def();
    png_jump_buffer *getJumpBuffer();
    // Jumps back to the caller's setjmp
    void fail();
    void setFile(FILE *file);
    bool readInfo();
    const PngDecoder &getDecoder() const;
    void setChannels(int channels);
    void readImage(png_bytepp rows) const;
    PngEncoder *getEncoder();
    void setEncoder(PngEncoder *encoder);

private:
    png_struct_def(const png_struct_def &other);
    png_struct_def &operator=(const png_struct_def &other);

    static const size_t MAXIMUM_FILE_BYTES = (size_t)1 << 28;

    png_jump_buffer jump;
    FILE *file;
    PngDecoder decoder;
    int channels;
    PngEncoder *encoder;
};

struct png_info_def {
};

#endif
