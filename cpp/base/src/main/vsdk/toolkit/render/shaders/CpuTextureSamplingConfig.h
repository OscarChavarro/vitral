#ifndef __CPU_TEXTURE_SAMPLING_CONFIG__
#define __CPU_TEXTURE_SAMPLING_CONFIG__

class ColorRgb;
class Vector3Dd;
class Image;
class NormalMap;

class CpuTextureSamplingConfig {
private:
    static double textureOffsetUTexels;
    static double textureOffsetVTexels;
    static const double NORMAL_OFFSET_U_TEXELS;
    static const double NORMAL_OFFSET_V_TEXELS;

public:
    static void setTextureOffsetTexels(double uTexels, double vTexels);
    /// BORROW: `textureRef`: valid during the call; never deleted here.
    static ColorRgb sample(Image* textureRef, double u, double v);
    /// BORROW: `normalMapRef`: valid during the call; never deleted here.
    static Vector3Dd sampleNormal(NormalMap* normalMapRef, double u, double v);
};

#endif
