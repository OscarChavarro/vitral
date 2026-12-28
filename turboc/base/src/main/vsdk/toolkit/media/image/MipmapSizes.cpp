#include "vsdk/toolkit/media/image/MipmapSizes.h"

BOOLEAN
MipmapSizes::isPowerOfTwo(int number)
{
    return number > 0 && (number & (number - 1)) == 0;
}

int
MipmapSizes::computeSide(int side, int level)
{
    const int result = side >> level;
    return result < 1 ? 1 : result;
}

int
MipmapSizes::computeLevelCount(int width, int height)
{
    int count = 1;
    for ( int side = width > height ? width : height; side > 1; side /= 2 ) {
        count++;
    }
    return count;
}
