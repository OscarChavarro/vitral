#ifndef __VERTEX__
#define __VERTEX__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

class Vertex3D {
  public:
    Vector3Df position{0.0f, 0.0f, 0.0f};
    Vector3Df normal{0.0f, 0.0f, 0.0f};
    Vector3Df color{0.0f, 0.0f, 0.0f};
    Vector2Df textureCoordinate{0.0f, 0.0f};
};

#endif
