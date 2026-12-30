#ifndef __BUMP_TEXTURE_FIXTURE__
#define __BUMP_TEXTURE_FIXTURE__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"

class TextureUtils;

class BumpTextureFixture {
  private:
    /// BORROW: noise of the caller; must outlive this object; never deleted here.
    const ProceduralNoise * const proceduralNoiseRef;
    /// BORROW: object of the caller; must outlive this one; never deleted here.
    TextureUtils * const textureUtilsRef;

  public:
    /// BORROW: `inProceduralNoiseRef`: noise of the caller; must outlive this object; never
    /// deleted here.
    /// BORROW: `inTextureUtilsRef`: object of the caller; must outlive this one; never deleted here.
    BumpTextureFixture(const ProceduralNoise *inProceduralNoiseRef, TextureUtils *inTextureUtilsRef);

    /// BORROW: `normalRef`: valid during the call; never deleted here.
    void bumps(
        double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const;
    /// BORROW: `normalRef`: valid during the call; never deleted here.
    void dents(
        double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const;
    /// BORROW: `normalRef`: valid during the call; never deleted here.
    void ripples(
        double x, double y, double z, double bumpAmount, double frequency,
        double phase, int numberOfWaves, Vector3Dd *normalRef) const;
    /// BORROW: `normalRef`: valid during the call; never deleted here.
    void waves(
        double x, double y, double z, double bumpAmount, double frequency,
        double phase, int numberOfWaves, Vector3Dd *normalRef) const;
    /// BORROW: `normalRef`: valid during the call; never deleted here.
    void wrinkles(
        double x, double y, double z, double bumpAmount, Vector3Dd *normalRef) const;
};

#endif
