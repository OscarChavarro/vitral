#ifndef __VITRAL_ZLIB_ZLIB__
#define __VITRAL_ZLIB_ZLIB__

// The part of the zlib API that the kernel uses: one shot decompression of a zlib stream (RFC 1950 and 1951).
typedef unsigned char Bytef;
typedef unsigned long uLong;
typedef uLong uLongf;

#define Z_OK 0
#define Z_DATA_ERROR (-3)
#define Z_MEM_ERROR (-4)
#define Z_BUF_ERROR (-5)

int uncompress(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen) asm("uncompress");

#endif
