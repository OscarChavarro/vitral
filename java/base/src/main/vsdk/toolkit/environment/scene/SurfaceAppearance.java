package vsdk.toolkit.environment.scene;

import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.NormalMap;

/**
The VITRAL appearance of a surface: what an opaque material index of a hit
(`RayHit.getMaterialIndex`) stands for in the simple raytracer. The geometric
queries never see it; other integrators keep their own table of materials for
the same indices.

It only points to its parts, any of which may be null.
*/
public final class SurfaceAppearance {
    /// BORROW: material of the body described, may be null; valid while the body keeps it.
    private final SimpleMaterial materialRef;
    /// BORROW: texture of the body described, may be null; valid while the body keeps it.
    private final Image textureRef;
    /// BORROW: normal map of the body described, may be null; valid while the body keeps it.
    private final NormalMap normalMapRef;

    public SurfaceAppearance()
    {
        this(null, null, null);
    }

    /// BORROW: `inMaterialRef`: kept in attribute `materialRef` (see its owner).
    public SurfaceAppearance(SimpleMaterial inMaterialRef)
    {
        this(inMaterialRef, null, null);
    }

    /// BORROW: `inMaterialRef`: kept in attribute `materialRef` (see its owner).
    /// BORROW: `inTextureRef`: kept in attribute `textureRef` (see its owner).
    public SurfaceAppearance(SimpleMaterial inMaterialRef, Image inTextureRef)
    {
        this(inMaterialRef, inTextureRef, null);
    }

    /// BORROW: `inMaterialRef`: kept in attribute `materialRef` (see its owner).
    /// BORROW: `inTextureRef`: kept in attribute `textureRef` (see its owner).
    /// BORROW: `inNormalMapRef`: kept in attribute `normalMapRef` (see its owner).
    public SurfaceAppearance(SimpleMaterial inMaterialRef, Image inTextureRef, NormalMap inNormalMapRef)
    {
        materialRef = inMaterialRef;
        textureRef = inTextureRef;
        normalMapRef = inNormalMapRef;
    }

    /// BORROW (return): attribute `materialRef`.
    public SimpleMaterial getMaterial()
    {
        return materialRef;
    }

    /// BORROW (return): attribute `textureRef`.
    public Image getTexture()
    {
        return textureRef;
    }

    /// BORROW (return): attribute `normalMapRef`.
    public NormalMap getNormalMap()
    {
        return normalMapRef;
    }

    /** @return this appearance, with the parts of `other` where it has none */
    public SurfaceAppearance completedWith(SurfaceAppearance other)
    {
        return new SurfaceAppearance(materialRef != null ? materialRef : other.materialRef,
            textureRef != null ? textureRef : other.textureRef,
            normalMapRef != null ? normalMapRef : other.normalMapRef);
    }
}
