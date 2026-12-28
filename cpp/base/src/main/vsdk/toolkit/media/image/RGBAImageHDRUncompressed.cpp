#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"

const int RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL;

// The array of pixels is also an array of their components
static_assert(sizeof(RGBAPixelHDR) == RGBAImageHDRUncompressed::COMPONENTS_PER_PIXEL * sizeof(unsigned short),
              "RGBAPixelHDR has only its four components");

RGBAImageHDRUncompressed::RGBAImageHDRUncompressed() : xSize(0), ySize(0), data(nullptr) {
}

RGBAImageHDRUncompressed::~RGBAImageHDRUncompressed() {
    delete[] data;
}

void RGBAImageHDRUncompressed::allocate(int w, int h) {
    xSize = w;
    ySize = h;
    delete[] data;
    data = new RGBAPixelHDR[w * h]();
}

unsigned short *RGBAImageHDRUncompressed::getRawImageDirectBuffer() {
    return reinterpret_cast<unsigned short *>(data);
}

const unsigned short *RGBAImageHDRUncompressed::getRawImageDirectBuffer() const {
    return reinterpret_cast<const unsigned short *>(data);
}
