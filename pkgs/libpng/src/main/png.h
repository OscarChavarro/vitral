#ifndef __VITRAL_LIBPNG_PNG__
#define __VITRAL_LIBPNG_PNG__

// The part of the libpng API that Vitral's ImagePersistence calls. Only 8 bit, non interlaced gray, RGB, palette and
// RGBA images are read (png_read_info fails on any other), and 8 bit RGB and palette images are written, without
// compression. The symbols have a vitral_ prefix, so a program can also load the real libpng (a GUI toolkit does)
// without a clash.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef uint32_t png_uint_32;
typedef size_t png_size_t;
typedef unsigned char png_byte;
typedef png_byte *png_bytep;
typedef png_bytep *png_bytepp;
typedef void *png_voidp;
struct png_color_struct {
    png_byte red;
    png_byte green;
    png_byte blue;
};
typedef struct png_color_struct png_color;
typedef const png_color *png_const_colorp;
typedef struct png_struct_def *png_structp;
typedef png_structp *png_structpp;
typedef struct png_info_def *png_infop;
typedef png_infop *png_infopp;
typedef void (*png_error_ptr)(png_structp, const char *);
typedef void (*png_rw_ptr)(png_structp, png_bytep, png_size_t);
typedef void (*png_flush_ptr)(png_structp);

#define PNG_LIBPNG_VER_STRING "1.6.0"
#define PNG_COLOR_TYPE_GRAY 0
#define PNG_COLOR_TYPE_RGB 2
#define PNG_COLOR_TYPE_PALETTE 3
#define PNG_COLOR_TYPE_GRAY_ALPHA 4
#define PNG_COLOR_TYPE_RGB_ALPHA 6
#define PNG_INTERLACE_NONE 0
#define PNG_COMPRESSION_TYPE_DEFAULT 0
#define PNG_FILTER_TYPE_DEFAULT 0
#define PNG_INFO_tRNS 0x0010
#define PNG_FILLER_AFTER 1

// Errors jump back to the caller's setjmp(png_jmpbuf(png)): with the C library's setjmp, or with the compiler's own
// where there is no C library setjmp (the minimal kernel defines VITRAL_PNG_BUILTIN_SETJMP). A test of the header
// can not tell: a freestanding compiler still finds the host's <setjmp.h>.
#ifndef VITRAL_PNG_BUILTIN_SETJMP
#include <setjmp.h>
typedef jmp_buf png_jump_buffer;
#define png_jmpbuf(png) (*png_get_jump_buffer(png))
#else
typedef void *png_jump_buffer[5];
#define png_jmpbuf(png) (*png_get_jump_buffer(png))
#ifndef setjmp
#define setjmp(buffer) __builtin_setjmp(buffer)
#endif
#endif

png_jump_buffer *png_get_jump_buffer(png_structp png) __asm__("vitral_png_get_jump_buffer");
png_structp png_create_read_struct(const char *version, png_voidp error_ptr, png_error_ptr error_fn,
                                   png_error_ptr warning_fn) __asm__("vitral_png_create_read_struct");
png_infop png_create_info_struct(png_structp png) __asm__("vitral_png_create_info_struct");
void png_destroy_read_struct(png_structpp png, png_infopp info, png_infopp end_info)
    __asm__("vitral_png_destroy_read_struct");
void png_init_io(png_structp png, FILE *file) __asm__("vitral_png_init_io");
void png_read_info(png_structp png, png_infop info) __asm__("vitral_png_read_info");
png_uint_32 png_get_image_width(png_structp png, png_infop info) __asm__("vitral_png_get_image_width");
png_uint_32 png_get_image_height(png_structp png, png_infop info) __asm__("vitral_png_get_image_height");
png_byte png_get_color_type(png_structp png, png_infop info) __asm__("vitral_png_get_color_type");
png_byte png_get_bit_depth(png_structp png, png_infop info) __asm__("vitral_png_get_bit_depth");
png_uint_32 png_get_valid(png_structp png, png_infop info, png_uint_32 flag) __asm__("vitral_png_get_valid");
void png_set_strip_16(png_structp png) __asm__("vitral_png_set_strip_16");
void png_set_palette_to_rgb(png_structp png) __asm__("vitral_png_set_palette_to_rgb");
void png_set_expand_gray_1_2_4_to_8(png_structp png) __asm__("vitral_png_set_expand_gray_1_2_4_to_8");
void png_set_tRNS_to_alpha(png_structp png) __asm__("vitral_png_set_tRNS_to_alpha");
void png_set_gray_to_rgb(png_structp png) __asm__("vitral_png_set_gray_to_rgb");
void png_set_strip_alpha(png_structp png) __asm__("vitral_png_set_strip_alpha");
void png_set_filler(png_structp png, png_uint_32 filler, int flags) __asm__("vitral_png_set_filler");
void png_read_update_info(png_structp png, png_infop info) __asm__("vitral_png_read_update_info");
void png_read_image(png_structp png, png_bytepp rows) __asm__("vitral_png_read_image");

png_structp png_create_write_struct(const char *version, png_voidp error_ptr, png_error_ptr error_fn,
                                    png_error_ptr warning_fn) __asm__("vitral_png_create_write_struct");
void png_destroy_write_struct(png_structpp png, png_infopp info) __asm__("vitral_png_destroy_write_struct");
void png_set_write_fn(png_structp png, png_voidp io_ptr, png_rw_ptr write_fn, png_flush_ptr flush_fn)
    __asm__("vitral_png_set_write_fn");
png_voidp png_get_io_ptr(png_structp png) __asm__("vitral_png_get_io_ptr");
void png_set_IHDR(png_structp png, png_infop info, png_uint_32 width, png_uint_32 height, int bit_depth,
                  int color_type, int interlace_method, int compression_method, int filter_method)
    __asm__("vitral_png_set_IHDR");
void png_set_PLTE(png_structp png, png_infop info, png_const_colorp palette, int num_palette)
    __asm__("vitral_png_set_PLTE");
void png_write_info(png_structp png, png_infop info) __asm__("vitral_png_write_info");
void png_write_row(png_structp png, png_bytep row) __asm__("vitral_png_write_row");
void png_write_end(png_structp png, png_infop info) __asm__("vitral_png_write_end");

#endif
