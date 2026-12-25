#ifndef __PUSH_CONSTANT_RASTER__
#define __PUSH_CONSTANT_RASTER__

#include "java/util/ArrayList.h"

#include "vsdk/toolkit/common/linealAlgebra/Vector3Df.h"

class PushConstantRaster {
  public:
    PushConstantRaster()
        : modelMatrix(16)
    {
        for (long int i = 0; i < modelMatrix.size(); i++) {
            modelMatrix.set(i, 0.0f);
        }
        modelMatrix.set(0, 1.0f);
        modelMatrix.set(5, 1.0f);
        modelMatrix.set(10, 1.0f);
        modelMatrix.set(15, 1.0f);
    }

    java::ArrayList<float> modelMatrix;
    Vector3Df lightPosition{10.0f, -8.0f, 15.0f};
    unsigned int objIndex{0};
    float lightIntensity{100.0f};
    int lightType{0};
};

#endif
