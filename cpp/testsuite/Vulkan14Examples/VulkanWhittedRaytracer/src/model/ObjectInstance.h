#ifndef __OBJECT_INSTANCE__
#define __OBJECT_INSTANCE__

#include <cstdint>

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"

class ObjectInstance {
  public:
    Matrix4x4f transform{};
    uint32_t objIndex{0};
    uint32_t sbtRecordOffset{0};
};

#endif
