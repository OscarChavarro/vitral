#ifndef __HALF_FLOAT_MIPMAPS__
#define __HALF_FLOAT_MIPMAPS__

class RGBAImageHDRUncompressed;

/**
The smaller versions of the images whose components are half precision
floating point numbers (`RGBAImageHDRUncompressed`), and those numbers.
*/
class HalfFloatMipmaps {
  private:
    HalfFloatMipmaps();

  public:
    /// The bits of a 1
    static const unsigned short ONE = 0x3c00;

    static float decode(unsigned short bits);
    /// The closest one, or an infinite if it is too large
    static unsigned short encode(float value);

    /// @return the half in each side that has more than a pixel: the average of each four points
    /// OWN (return): new object; the caller deletes it.
    static RGBAImageHDRUncompressed *createHalf(const RGBAImageHDRUncompressed &image);
};

#endif
