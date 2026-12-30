#ifndef __COLOR_TEXTURE_FIXTURE__
#define __COLOR_TEXTURE_FIXTURE__

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/palette/RGBAColorPalette.h"
#include "vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.h"
class TextureUtils;

class ColorTextureFixture {
  private:
    /// BORROW: noise of the caller; must outlive this object; never deleted here.
    const ProceduralNoise * const proceduralNoiseRef;
    /// BORROW: object of the caller; must outlive this one; never deleted here.
    const TextureUtils * const textureUtilsRef;

  public:
    /// BORROW: `inProceduralNoiseRef`: noise of the caller; must outlive this object; never
    /// deleted here.
    /// BORROW: `inTextureUtilsRef`: object of the caller; must outlive this one; never deleted here.
    ColorTextureFixture(const ProceduralNoise *inProceduralNoiseRef, const TextureUtils *inTextureUtilsRef);

    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void agate(
        double x, double y, double z, int octaves, const RGBAColorPalette *colorMapRef,
        ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void bozo(
        double x, double y, double z, double turbulence, int octaves,
        const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorRef`, `color1Ref`, `color2Ref`: valid during the call; never deleted here.
    void brick(
        double x, double y, double z, ColorRgba *colorRef, const ColorRgba *color1Ref,
        const ColorRgba *color2Ref, double mortar) const;
    /// BORROW: `colorRef`, `color1Ref`, `color2Ref`: valid during the call; never deleted here.
    void checker(
        double x, double y, double z, ColorRgba *colorRef, const ColorRgba *color1Ref,
        const ColorRgba *color2Ref, double smallTolerance) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void gradient(
        double x, double y, double z, double turbulence,
        const RGBAColorPalette *colorMapRef, Vector3Dd textureGradient, int octaves,
        ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void granite(double x, double y, double z, const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void marble(
        double x, double y, double z, double turbulence, int octaves,
        const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void spotted(double x, double y, double z, const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void wood(
        double x, double y, double z, double turbulence, int octaves,
        const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void leopard(
        double x, double y, double z, double turbulence, int octaves,
        const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
    /// BORROW: `colorMapRef`, `colorRef`: valid during the call; never deleted here.
    void onion(
        double x, double y, double z, double turbulence, int octaves,
        const RGBAColorPalette *colorMapRef, ColorRgba *colorRef) const;
};

#endif
