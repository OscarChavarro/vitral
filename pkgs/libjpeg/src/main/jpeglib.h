#ifndef __VITRAL_LIBJPEG_JPEGLIB__
#define __VITRAL_LIBJPEG_JPEGLIB__

// The part of the libjpeg API that Vitral's ImagePersistence calls. Reading: baseline sequential JPEG (ITU-T T.81),
// Huffman coded, gray or YCbCr, in one interleaved scan, with restart markers; with libjpeg's default methods (the
// slow integer IDCT, smooth upsampling of 2x1, 2x2 and 1x2 subsampled chroma), so the samples are those of libjpeg.
// Writing: baseline YCbCr without subsampling, with the standard tables scaled by the quality. An error does not end
// the program: a read gives a 0 x 0 image, a write gives an incomplete file. The symbols have a vitral_ prefix, so a
// program can also load the real libjpeg without a clash.
#include <stddef.h>
#include <stdio.h>

typedef unsigned char JSAMPLE;
typedef JSAMPLE *JSAMPROW;
typedef JSAMPROW *JSAMPARRAY;
typedef unsigned int JDIMENSION;
#ifndef HAVE_BOOLEAN
typedef int boolean;
#endif
#ifndef FALSE
#define FALSE 0
#endif
#ifndef TRUE
#define TRUE 1
#endif
#define JPEG_HEADER_OK 1

typedef enum {
    JCS_UNKNOWN,
    JCS_GRAYSCALE,
    JCS_RGB,
    JCS_YCbCr
} J_COLOR_SPACE;

// Kept for the callers; the messages go to stderr
struct jpeg_error_mgr {
    int msg_code;
};

struct jpeg_decompress_struct {
    struct jpeg_error_mgr *err;
    J_COLOR_SPACE out_color_space;
    JDIMENSION image_width;
    JDIMENSION image_height;
    int num_components;
    JDIMENSION output_width;
    JDIMENSION output_height;
    int output_components;
    JDIMENSION output_scanline;
    struct JpegDecoderState *decoder;
};
typedef struct jpeg_decompress_struct *j_decompress_ptr;

struct jpeg_compress_struct {
    struct jpeg_error_mgr *err;
    JDIMENSION image_width;
    JDIMENSION image_height;
    int input_components;
    J_COLOR_SPACE in_color_space;
    JDIMENSION next_scanline;
    struct JpegEncoderState *encoder;
};
typedef struct jpeg_compress_struct *j_compress_ptr;

struct jpeg_error_mgr *jpeg_std_error(struct jpeg_error_mgr *err) __asm__("vitral_jpeg_std_error");

void jpeg_create_decompress(j_decompress_ptr cinfo) __asm__("vitral_jpeg_create_decompress");
void jpeg_stdio_src(j_decompress_ptr cinfo, FILE *file) __asm__("vitral_jpeg_stdio_src");
int jpeg_read_header(j_decompress_ptr cinfo, boolean require_image) __asm__("vitral_jpeg_read_header");
boolean jpeg_start_decompress(j_decompress_ptr cinfo) __asm__("vitral_jpeg_start_decompress");
JDIMENSION jpeg_read_scanlines(j_decompress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION max_lines)
    __asm__("vitral_jpeg_read_scanlines");
boolean jpeg_finish_decompress(j_decompress_ptr cinfo) __asm__("vitral_jpeg_finish_decompress");
void jpeg_destroy_decompress(j_decompress_ptr cinfo) __asm__("vitral_jpeg_destroy_decompress");

void jpeg_create_compress(j_compress_ptr cinfo) __asm__("vitral_jpeg_create_compress");
void jpeg_stdio_dest(j_compress_ptr cinfo, FILE *file) __asm__("vitral_jpeg_stdio_dest");
void jpeg_set_defaults(j_compress_ptr cinfo) __asm__("vitral_jpeg_set_defaults");
void jpeg_set_quality(j_compress_ptr cinfo, int quality, boolean force_baseline) __asm__("vitral_jpeg_set_quality");
void jpeg_start_compress(j_compress_ptr cinfo, boolean write_all_tables) __asm__("vitral_jpeg_start_compress");
JDIMENSION jpeg_write_scanlines(j_compress_ptr cinfo, JSAMPARRAY scanlines, JDIMENSION num_lines)
    __asm__("vitral_jpeg_write_scanlines");
void jpeg_finish_compress(j_compress_ptr cinfo) __asm__("vitral_jpeg_finish_compress");
void jpeg_destroy_compress(j_compress_ptr cinfo) __asm__("vitral_jpeg_destroy_compress");

#endif
