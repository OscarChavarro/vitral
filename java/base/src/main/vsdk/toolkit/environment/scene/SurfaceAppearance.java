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
    private final SimpleMaterial material;
    private final Image texture;
    private final NormalMap normalMap;

    public SurfaceAppearance()
    {
        this(null, null, null);
    }

    public SurfaceAppearance(SimpleMaterial inMaterial)
    {
        this(inMaterial, null, null);
    }

    public SurfaceAppearance(SimpleMaterial inMaterial, Image inTexture)
    {
        this(inMaterial, inTexture, null);
    }

    public SurfaceAppearance(SimpleMaterial inMaterial, Image inTexture, NormalMap inNormalMap)
    {
        material = inMaterial;
        texture = inTexture;
        normalMap = inNormalMap;
    }

    public SimpleMaterial getMaterial()
    {
        return material;
    }

    public Image getTexture()
    {
        return texture;
    }

    public NormalMap getNormalMap()
    {
        return normalMap;
    }

    /** @return this appearance, with the parts of `other` where it has none */
    public SurfaceAppearance completedWith(SurfaceAppearance other)
    {
        return new SurfaceAppearance(material != null ? material : other.material,
            texture != null ? texture : other.texture,
            normalMap != null ? normalMap : other.normalMap);
    }
}
