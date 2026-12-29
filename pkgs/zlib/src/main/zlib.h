#ifndef __VITRAL_ZLIB_ZLIB__
#define __VITRAL_ZLIB_ZLIB__

// The part of the zlib API that Vitral uses: decompression of deflate data (RFC 1951), alone or in zlib (RFC 1950) and
// gzip (RFC 1952) streams, in one call (uncompress) or in pieces (inflate), and the two checksums. There is no
// compression.
// The symbols have a vitral_ prefix, so a program can also load the real zlib (a GUI toolkit does) without a clash.
typedef unsigned char Bytef;
typedef unsigned int uInt;
typedef unsigned long uLong;
typedef uLong uLongf;
typedef void *voidpf;

#define Z_NULL 0
#define Z_NO_FLUSH 0
#define Z_FINISH 4
#define Z_OK 0
#define Z_STREAM_END 1
#define Z_NEED_DICT 2
#define Z_STREAM_ERROR (-2)
#define Z_DATA_ERROR (-3)
#define Z_MEM_ERROR (-4)
#define Z_BUF_ERROR (-5)
#define MAX_WBITS 15

typedef voidpf (*alloc_func)(voidpf opaque, uInt items, uInt size);
typedef void (*free_func)(voidpf opaque, voidpf address);

// The fields a caller of the real zlib sets and reads. zalloc, zfree and opaque are kept but not called.
typedef struct z_stream_s {
    const Bytef *next_in;
    uInt avail_in;
    uLong total_in;
    Bytef *next_out;
    uInt avail_out;
    uLong total_out;
    const char *msg;
    struct ZlibInflateState *state;
    alloc_func zalloc;
    free_func zfree;
    voidpf opaque;
    // Of a zlib stream: the checksum of the output, or the one of the dictionary that is needed
    uLong adler;
} z_stream;
typedef z_stream *z_streamp;

// windowBits 8 to 15: zlib framing; 16 more: gzip framing; negative: no framing. A 32 KiB window is always kept.
int inflateInit2(z_streamp stream, int windowBits) __asm__("vitral_inflateInit2");
// The flush argument is not used: every call inflates as much as the input and the output allow.
int inflate(z_streamp stream, int flush) __asm__("vitral_inflate");
// After Z_NEED_DICT, the bytes that the compressor had as dictionary; without framing, at any moment
int inflateSetDictionary(z_streamp stream, const Bytef *dictionary, uInt length) __asm__("vitral_inflateSetDictionary");
int inflateReset(z_streamp stream) __asm__("vitral_inflateReset");
int inflateEnd(z_streamp stream) __asm__("vitral_inflateEnd");
int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen) __asm__("vitral_uncompress");
uLong adler32(uLong adler, const Bytef *buffer, uInt length) __asm__("vitral_adler32");
uLong crc32(uLong crc, const Bytef *buffer, uInt length) __asm__("vitral_crc32");

#endif
