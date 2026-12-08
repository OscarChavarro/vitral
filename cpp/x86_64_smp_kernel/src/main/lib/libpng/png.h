#ifndef __VITRAL_LIBPNG_PNG__
#define __VITRAL_LIBPNG_PNG__

// The part of the libpng read API that Vitral's ImagePersistence calls. Only 8 bit, non interlaced gray, RGB and RGBA
// images are read; png_read_info fails on any other.
#include <stdint.h>
#include <stdio.h>

typedef uint32_t png_uint_32;
typedef unsigned char png_byte;
typedef png_byte *png_bytep;
typedef png_bytep *png_bytepp;
typedef void *png_voidp;
typedef struct png_struct_def *png_structp;
typedef struct png_info_def *png_infop;
typedef void (*png_error_ptr)(png_structp, const char *);

#define PNG_LIBPNG_VER_STRING "1.6.0"
#define PNG_COLOR_TYPE_GRAY 0
#define PNG_COLOR_TYPE_RGB 2
#define PNG_COLOR_TYPE_PALETTE 3
#define PNG_COLOR_TYPE_GRAY_ALPHA 4
#define PNG_COLOR_TYPE_RGB_ALPHA 6
#define PNG_INFO_tRNS 0x0010
#define PNG_FILLER_AFTER 1
#define png_jmpbuf(png) png_get_jump_buffer(png)
#ifndef setjmp
#define setjmp(buffer) __builtin_setjmp(buffer)
#endif

void **png_get_jump_buffer(png_structp png) asm("png_get_jump_buffer");
png_structp png_create_read_struct(const char *version, png_voidp error_ptr, png_error_ptr error_fn,
                                   png_error_ptr warning_fn) asm("png_create_read_struct");
png_infop png_create_info_struct(png_structp png) asm("png_create_info_struct");
void png_destroy_read_struct(png_structp *png, png_infop *info, png_infop *end_info) asm("png_destroy_read_struct");
void png_init_io(png_structp png, FILE *file) asm("png_init_io");
void png_read_info(png_structp png, png_infop info) asm("png_read_info");
png_uint_32 png_get_image_width(png_structp png, png_infop info) asm("png_get_image_width");
png_uint_32 png_get_image_height(png_structp png, png_infop info) asm("png_get_image_height");
png_byte png_get_color_type(png_structp png, png_infop info) asm("png_get_color_type");
png_byte png_get_bit_depth(png_structp png, png_infop info) asm("png_get_bit_depth");
png_uint_32 png_get_valid(png_structp png, png_infop info, png_uint_32 flag) asm("png_get_valid");
void png_set_strip_16(png_structp png) asm("png_set_strip_16");
void png_set_palette_to_rgb(png_structp png) asm("png_set_palette_to_rgb");
void png_set_expand_gray_1_2_4_to_8(png_structp png) asm("png_set_expand_gray_1_2_4_to_8");
void png_set_tRNS_to_alpha(png_structp png) asm("png_set_tRNS_to_alpha");
void png_set_gray_to_rgb(png_structp png) asm("png_set_gray_to_rgb");
void png_set_strip_alpha(png_structp png) asm("png_set_strip_alpha");
void png_set_filler(png_structp png, png_uint_32 filler, int flags) asm("png_set_filler");
void png_read_update_info(png_structp png, png_infop info) asm("png_read_update_info");
void png_read_image(png_structp png, png_bytepp rows) asm("png_read_image");

#endif
