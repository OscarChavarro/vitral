import type { Image } from "../../media/image/Image.js";
import type { NormalMap } from "../../media/image/NormalMap.js";
import type { SimpleMaterial } from "../material/SimpleMaterial.js";

/**
The VITRAL appearance of a surface: what an opaque material index of a hit
(`RayHit.getMaterialIndex`) stands for in the simple raytracer. The geometric
queries never see it; other integrators keep their own table of materials for
the same indices.

It only points to its parts, any of which may be null.
*/
export class SurfaceAppearance {
    /// BORROW: material of the body described, may be null; valid while the body keeps it
    private readonly materialRef: SimpleMaterial | null;
    /// BORROW: texture of the body described, may be null; valid while the body keeps it
    private readonly textureRef: Image | null;
    /// BORROW: normal map of the body described, may be null; valid while the body keeps it
    private readonly normalMapRef: NormalMap | null;

    /// BORROW: `inMaterialRef`: kept in attribute `materialRef`
    /// BORROW: `inTextureRef`: kept in attribute `textureRef`
    /// BORROW: `inNormalMapRef`: kept in attribute `normalMapRef`
    public constructor(
        inMaterialRef: SimpleMaterial | null = null,
        inTextureRef: Image | null = null,
        inNormalMapRef: NormalMap | null = null,
    ) {
        this.materialRef = inMaterialRef;
        this.textureRef = inTextureRef;
        this.normalMapRef = inNormalMapRef;
    }

    /// BORROW (return): attribute `materialRef`
    public getMaterial(): SimpleMaterial | null {
        return this.materialRef;
    }

    /// BORROW (return): attribute `textureRef`
    public getTexture(): Image | null {
        return this.textureRef;
    }

    /// BORROW (return): attribute `normalMapRef`
    public getNormalMap(): NormalMap | null {
        return this.normalMapRef;
    }

    /** @return this appearance, with the parts of `other` where it has none */
    public completedWith(other: SurfaceAppearance): SurfaceAppearance {
        return new SurfaceAppearance(
            this.materialRef !== null ? this.materialRef : other.materialRef,
            this.textureRef !== null ? this.textureRef : other.textureRef,
            this.normalMapRef !== null ? this.normalMapRef : other.normalMapRef,
        );
    }
}
