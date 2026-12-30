#ifndef __BEER_LAMBERT_PRESET_MAPPER__
#define __BEER_LAMBERT_PRESET_MAPPER__

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"

class BeerLambertPresetMapper {
  public:
    static Vector3Df
    baseCoeffForPreset(int preset)
    {
        switch (preset) {
        case 1:
            return Vector3Df(0.18f, 0.03f, 0.18f);
        case 2:
            return Vector3Df(0.05f, 0.12f, 0.30f);
        case 3:
            return Vector3Df(0.30f, 0.18f, 0.03f);
        case 0:
        default:
            return Vector3Df(0.04f, 0.04f, 0.04f);
        }
    }
};

#endif
