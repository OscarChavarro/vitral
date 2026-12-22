import type { List } from "../../../../java/util/List.js";
import { Vector3Dd } from "../../common/linealAlgebra/Vector3Dd.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";

/**
What an `IndirectIlluminationProvider` reads about the surface point being
shaded: the lights of the scene, the hit (point, texture coordinate, mesh
and triangle identifiers), the shading normal (after the bump map) and the
material. The caller owns all of them; the query only points to them.

Immutable value. C++ keeps a copy of the shading normal, and so does this
port; a null light of the list is skipped by the providers, as a C++ null
pointer.
*/
export class IndirectIlluminationQuery {
    private readonly lights: List<Light | null>;
    private readonly hit: RayHit | null;
    private readonly shadingNormal: Vector3Dd;
    private readonly material: SimpleMaterial | null;

    public constructor(
        inLights: List<Light | null>,
        inHit: RayHit | null,
        inShadingNormal: Vector3Dd,
        inMaterial: SimpleMaterial | null,
    ) {
        this.lights = inLights;
        this.hit = inHit;
        this.shadingNormal = new Vector3Dd(inShadingNormal);
        this.material = inMaterial;
    }

    public getLights(): List<Light | null> {
        return this.lights;
    }

    public getHit(): RayHit | null {
        return this.hit;
    }

    public getShadingNormal(): Vector3Dd {
        return this.shadingNormal;
    }

    public getMaterial(): SimpleMaterial | null {
        return this.material;
    }
}
