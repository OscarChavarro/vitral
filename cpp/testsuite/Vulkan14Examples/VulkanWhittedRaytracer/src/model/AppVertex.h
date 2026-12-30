#ifndef __APP_VERTEX__
#define __APP_VERTEX__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"

class AppVertex {
  public:
    Vector3Df pos;
    Vector3Df nrm;
    Vector3Df color;
    Vector2Df texCoord;

    void
    setNormal(const Vector3Df &normal)
    {
        nrm = normal;
    }
    static Vector3Df computeTriangleNormal(
        const AppVertex &v0, const AppVertex &v1, const AppVertex &v2);
};

#endif
