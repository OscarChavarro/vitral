#ifndef __SURFACE_APPEARANCE__
#define __SURFACE_APPEARANCE__

#include "vsdk/toolkit/common/VSDK.h"

class SimpleMaterial;
class Image;
class NormalMap;

/**
The VITRAL appearance of a surface: what an opaque material index of a hit
(`RayHit::getMaterialIndex`) stands for in the simple raytracer. The geometric
queries never see it; other integrators keep their own table of materials for
the same indices.

It only points to its parts, any of which may be null.
*/
class SurfaceAppearance {
  private:
    SimpleMaterial* material;
    Image* texture;
    NormalMap* normalMap;

  public:
    explicit SurfaceAppearance(SimpleMaterial* inMaterial = 0, Image* inTexture = 0, NormalMap* inNormalMap = 0) :
        material(inMaterial), texture(inTexture), normalMap(inNormalMap)
    {
    }

    SimpleMaterial* getMaterial() const { return material; }
    Image* getTexture() const { return texture; }
    NormalMap* getNormalMap() const { return normalMap; }

    /** @return this appearance, with the parts of `other` where it has none */
    SurfaceAppearance completedWith(const SurfaceAppearance& other) const
    {
        return SurfaceAppearance(material != 0 ? material : other.material,
            texture != 0 ? texture : other.texture,
            normalMap != 0 ? normalMap : other.normalMap);
    }
};

#endif
