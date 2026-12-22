#ifndef __TEXTURE_UTILS__
#define __TEXTURE_UTILS__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/SolidTextureStatistics.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"
class TextureUtils {
  private:
    ProceduralNoise* proceduralNoise;
    ArrayList<double> frequencyInstance;
    ArrayList<Vector3Dd> waveSourcesInstance;
    explicit TextureUtils(SolidTextureStatistics *stats);

  public:
    TextureUtils() : proceduralNoise(NULL) {}
    ~TextureUtils() { delete proceduralNoise; }

    void initialize(SolidTextureStatistics *stats);
    ProceduralNoise& getProceduralNoise();
    static double floorInline(double x);
    static double fabsInline(double x);
    inline double *waveFrequency() { return ArrayListStorage<double>::data(frequencyInstance); }
    inline Vector3Dd *waveSources() { return ArrayListStorage<Vector3Dd>::data(waveSourcesInstance); }
    static void computeColor(ColorRgba *color, const RGBAColorPalette *colorMap, double value);
    void initializeNoise(int numberOfWaves);
};

#endif
