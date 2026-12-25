import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { IndirectIlluminationQuery } from "./IndirectIlluminationQuery.js";
import { IndirectIlluminationProvider } from "./IndirectIlluminationProvider.js";
import { IndirectIlluminationReflectance } from "./IndirectIlluminationReflectance.js";

/**
No indirect illumination: the ambient heuristic is disabled and only the
direct lights (and the reflected and transmitted rays) light the scene.

GLSL counterpart: `etc/glslShaders/indirectIllumination/noIndirectIllumination.glsl`.
*/
export class NoIndirectIlluminationProvider extends IndirectIlluminationProvider {
    public constructor() {
        super();
    }

    /** @return black */
    public evaluateIrradiance(_query: IndirectIlluminationQuery): ColorRgb {
        return new ColorRgb(0.0, 0.0, 0.0);
    }

    public getReflectance(): IndirectIlluminationReflectance {
        return IndirectIlluminationReflectance.AMBIENT_COEFFICIENT;
    }

    public includesDirectDiffuse(): boolean {
        return false;
    }

    public getName(): string {
        return "noIndirectIllumination";
    }

    /// OWN (return): new object; the caller owns it
    public copy(): IndirectIlluminationProvider {
        return new NoIndirectIlluminationProvider();
    }
}
