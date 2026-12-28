#ifndef __MIPMAP_SIZES__
#define __MIPMAP_SIZES__

#include "vsdk/toolkit/common/VSDK.h"

/**
The sizes that a picture for a graphics card can have, and the ones of its smaller versions.
*/
class MipmapSizes {
  private:
    MipmapSizes();

  public:
    static BOOLEAN isPowerOfTwo(int number);
    /// @param level 0 for the whole picture
    /// @return a side of one of the smaller versions, at least 1
    static int computeSide(int side, int level);
    /// @return how many versions there are, from the whole picture to the one of only a pixel
    static int computeLevelCount(int width, int height);
};

#endif
