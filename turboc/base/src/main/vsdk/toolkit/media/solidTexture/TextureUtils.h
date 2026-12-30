#ifndef __TEXTURE_UTILS__
#define __TEXTURE_UTILS__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/statistics/SolidTextureStatistics.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"
class TextureUtils {
  private:
    /// OWN: deleted in the destructor; `initialize` resets it in place.
    ProceduralNoise* proceduralNoise;
    ArrayList<double> frequencyInstance;
    ArrayList<Vector3Dd> waveSourcesInstance;
    /// BORROW: `statsRef`: counters of the caller, or null; must outlive the noise that keeps them;
    /// never deleted here.
    explicit TextureUtils(SolidTextureStatistics *statsRef);

  public:
    TextureUtils() : proceduralNoise(NULL) {}
    ~TextureUtils() { delete proceduralNoise; }

    /// BORROW: `statsRef`: counters of the caller, or null; must outlive the noise that keeps them;
    /// never deleted here.
    void initialize(SolidTextureStatistics *statsRef);
    ProceduralNoise& getProceduralNoise();
    static double floorInline(double x);
    static double fabsInline(double x);
    /// BORROW (return): storage of this object, or null; valid until `initializeNoise` or its end;
    /// never deleted by the caller.
    inline double *waveFrequency() { return ArrayListStorage<double>::data(frequencyInstance); }
    /// BORROW (return): storage of this object, or null; valid until `initializeNoise` or its end;
    /// never deleted by the caller.
    inline Vector3Dd *waveSources() { return ArrayListStorage<Vector3Dd>::data(waveSourcesInstance); }
    /// BORROW: `colorRef`, `colorMapRef`: valid during the call; never deleted here.
    static void computeColor(ColorRgba *colorRef, const RGBAColorPalette *colorMapRef, double value);
    void initializeNoise(int numberOfWaves);
private:
    // Not copyable: declared and not defined
    TextureUtils(const TextureUtils&);
    TextureUtils& operator=(const TextureUtils&);
};

#endif
