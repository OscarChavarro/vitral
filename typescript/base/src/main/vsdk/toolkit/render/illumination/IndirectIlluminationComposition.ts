import { ArrayList } from "../../../../java/util/ArrayList.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { Image } from "../../media/image/Image.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import { CpuTextureSamplingConfig } from "../shaders/CpuTextureSamplingConfig.js";
import type { IndirectIlluminationProvider } from "./IndirectIlluminationProvider.js";
import type { IndirectIlluminationQuery } from "./IndirectIlluminationQuery.js";
import { IndirectIlluminationReflectance } from "./IndirectIlluminationReflectance.js";

/**
The schemes of indirect illumination that a renderer combines: their
contributions are added in the order of the composition. An empty
composition contributes nothing.

The composition owns its providers (a copy copies them), and reading it
does not change it, so one composition can be read from many threads.

The C++ copy constructor is `new IndirectIlluminationComposition(other)`,
and its `operator=` is `assign`.
*/
export class IndirectIlluminationComposition {
    private readonly providers: ArrayList<IndirectIlluminationProvider>;

    public constructor(other?: IndirectIlluminationComposition) {
        this.providers = new ArrayList<IndirectIlluminationProvider>();
        if (other !== undefined) {
            this.copyProvidersFrom(other);
        }
    }

    /** C++ `operator=`: this composition becomes a copy of `other` */
    public assign(other: IndirectIlluminationComposition): IndirectIlluminationComposition {
        if (this !== other) {
            this.deleteProviders();
            this.copyProvidersFrom(other);
        }
        return this;
    }

    private copyProvidersFrom(other: IndirectIlluminationComposition): void {
        for (let i = 0; i < other.providers.size(); i++) {
            this.providers.add(other.providers.get(i).copy());
        }
    }

    private deleteProviders(): void {
        this.providers.clear();
    }

    /** Adds `provider` at the end, and takes its ownership */
    public add(provider: IndirectIlluminationProvider | null): void {
        if (provider !== null) {
            this.providers.add(provider);
        }
    }

    public size(): number {
        return this.providers.size();
    }

    public get(index: number): IndirectIlluminationProvider {
        return this.providers.get(index);
    }

    /** @return true when one of the providers carries the direct diffuse transport */
    public includesDirectDiffuse(): boolean {
        for (let i = 0; i < this.providers.size(); i++) {
            if (this.providers.get(i).includesDirectDiffuse()) {
                return true;
            }
        }
        return false;
    }

    /**
    @return the sum, over the providers, of their irradiance times the
    reflectance of the material that each one names
    */
    public evaluateContribution(query: IndirectIlluminationQuery): ColorRgb {
        let r = 0.0;
        let g = 0.0;
        let b = 0.0;
        for (let i = 0; i < this.providers.size(); i++) {
            const provider: IndirectIlluminationProvider = this.providers.get(i);
            const irradiance: ColorRgb = provider.evaluateIrradiance(query);
            const reflectance: ColorRgb = IndirectIlluminationComposition.reflectanceOf(
                provider.getReflectance(),
                query,
            );
            r += reflectance.r() * irradiance.r();
            g += reflectance.g() * irradiance.g();
            b += reflectance.b() * irradiance.b();
        }
        return new ColorRgb(r, g, b);
    }

    /**
    @return the coefficient of the material of `query` that `reflectance` names
    */
    private static reflectanceOf(
        reflectance: IndirectIlluminationReflectance,
        query: IndirectIlluminationQuery,
    ): ColorRgb {
        const material: SimpleMaterial | null = query.getMaterial();
        if (material === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        if (reflectance === IndirectIlluminationReflectance.AMBIENT_COEFFICIENT) {
            return material.getAmbientReference();
        }
        let diffuse: ColorRgb = material.getDiffuseReference();
        const hit: RayHit | null = query.getHit();
        const texture: Image | null = query.getTexture();
        if (hit !== null && texture !== null) {
            // The same texel the direct diffuse term of the shaders reads
            diffuse = diffuse.multiply(CpuTextureSamplingConfig.sample(texture, hit.getU(), 1 - hit.getV())!);
        }
        return diffuse;
    }
}
