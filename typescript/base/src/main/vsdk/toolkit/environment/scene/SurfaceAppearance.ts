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
    private readonly material: SimpleMaterial | null;
    private readonly texture: Image | null;
    private readonly normalMap: NormalMap | null;

    public constructor(
        inMaterial: SimpleMaterial | null = null,
        inTexture: Image | null = null,
        inNormalMap: NormalMap | null = null,
    ) {
        this.material = inMaterial;
        this.texture = inTexture;
        this.normalMap = inNormalMap;
    }

    public getMaterial(): SimpleMaterial | null {
        return this.material;
    }

    public getTexture(): Image | null {
        return this.texture;
    }

    public getNormalMap(): NormalMap | null {
        return this.normalMap;
    }

    /** @return this appearance, with the parts of `other` where it has none */
    public completedWith(other: SurfaceAppearance): SurfaceAppearance {
        return new SurfaceAppearance(
            this.material !== null ? this.material : other.material,
            this.texture !== null ? this.texture : other.texture,
            this.normalMap !== null ? this.normalMap : other.normalMap,
        );
    }
}
