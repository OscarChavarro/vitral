#ifndef __PUSH_CONSTANT_RASTER__
#define __PUSH_CONSTANT_RASTER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

class PushConstantRaster {
  public:
    PushConstantRaster()
        : modelMatrix(16)
    {
        // Identity
        for (int i = 0; i < 16; i++) {
            modelMatrix.add(i % 5 == 0 ? 1.0f : 0.0f);
        }
    }

    java::ArrayList<float> modelMatrix;
    Vector3Df lightPosition{10.0f, -8.0f, 15.0f};
    unsigned int objIndex{0};
    float lightIntensity{100.0f};
    int lightType{0};
};

#endif
