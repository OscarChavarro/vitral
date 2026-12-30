import type { List } from "../../../../java/util/List.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import type { Image } from "../../media/image/Image.js";

/**
What an `IndirectIlluminationProvider` reads about the surface point being
shaded: the lights of the scene, the hit (point, texture coordinate, mesh
and triangle identifiers), the shading normal (after the bump map), the
material and the texture, if any. The caller owns all of them; the query only points to them.

Immutable value. C++ keeps a copy of the shading normal, and so does this
port; a null light of the list is skipped by the providers, as a C++ null
pointer.
*/
export class IndirectIlluminationQuery {
    /// BORROW: of the shader that makes the query; valid during the shading call
    private readonly lightsRef: List<Light | null>;
    /// BORROW: of the shader that makes the query; valid during the shading call
    private readonly hitRef: RayHit | null;
    private readonly shadingNormal: Vector3Dd;
    /// BORROW: of the shader that makes the query; valid during the shading call
    private readonly materialRef: SimpleMaterial | null;
    /// BORROW: of the shader that makes the query; valid during the shading call
    private readonly textureRef: Image | null;

    /// BORROW: `inHitRef`: kept in attribute `hitRef`
    /// BORROW: `inMaterialRef`: kept in attribute `materialRef`
    /// BORROW: `inTextureRef`: kept in attribute `textureRef`
    public constructor(
        inLights: List<Light | null>,
        inHitRef: RayHit | null,
        inShadingNormal: Vector3Dd,
        inMaterialRef: SimpleMaterial | null,
        inTextureRef: Image | null = null,
    ) {
        this.lightsRef = inLights;
        this.hitRef = inHitRef;
        this.shadingNormal = new Vector3Dd(inShadingNormal);
        this.materialRef = inMaterialRef;
        this.textureRef = inTextureRef;
    }

    public getLights(): List<Light | null> {
        return this.lightsRef;
    }

    /// BORROW (return): attribute `hitRef`
    public getHit(): RayHit | null {
        return this.hitRef;
    }

    public getShadingNormal(): Vector3Dd {
        return this.shadingNormal;
    }

    /// BORROW (return): attribute `materialRef`
    public getMaterial(): SimpleMaterial | null {
        return this.materialRef;
    }

    /// BORROW (return): attribute `textureRef`
    public getTexture(): Image | null {
        return this.textureRef;
    }
}
