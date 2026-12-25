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
    /// BORROW: material of the body described, may be null; valid while the body keeps it; never
    /// deleted here.
    SimpleMaterial* materialRef;
    /// BORROW: texture of the body described, may be null; valid while the body keeps it; never
    /// deleted here.
    Image* textureRef;
    /// BORROW: normal map of the body described, may be null; valid while the body keeps it; never
    /// deleted here.
    NormalMap* normalMapRef;

  public:
    /// BORROW: `inMaterialRef`: kept in attribute `materialRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inTextureRef`: kept in attribute `textureRef` (see its owner); never deleted here.
    /// BORROW: `inNormalMapRef`: kept in attribute `normalMapRef` (see its owner); never deleted
    /// here.
    explicit SurfaceAppearance(SimpleMaterial* inMaterialRef = 0, Image* inTextureRef = 0, NormalMap* inNormalMapRef = 0) :
        materialRef(inMaterialRef), textureRef(inTextureRef), normalMapRef(inNormalMapRef)
    {
    }

    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    SimpleMaterial* getMaterial() const { return materialRef; }
    /// BORROW (return): attribute `textureRef`; never deleted by the caller.
    Image* getTexture() const { return textureRef; }
    /// BORROW (return): attribute `normalMapRef`; never deleted by the caller.
    NormalMap* getNormalMap() const { return normalMapRef; }

    /** @return this appearance, with the parts of `other` where it has none */
    SurfaceAppearance completedWith(const SurfaceAppearance& other) const
    {
        return SurfaceAppearance(materialRef != 0 ? materialRef : other.materialRef,
            textureRef != 0 ? textureRef : other.textureRef,
            normalMapRef != 0 ? normalMapRef : other.normalMapRef);
    }
};

#endif
