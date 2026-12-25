import type { List } from "../../../../java/util/List.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Light } from "../../environment/light/Light.js";
import type { IndirectIlluminationQuery } from "./IndirectIlluminationQuery.js";
import { IndirectIlluminationProvider } from "./IndirectIlluminationProvider.js";
import { IndirectIlluminationReflectance } from "./IndirectIlluminationReflectance.js";

/**
The classical ambient heuristic of the Whitted illumination model: a
constant irradiance, the sum of the emissions of the ambient lights of the
scene, scattered by the ambient coefficient of `SimpleMaterial`. It does
not depend on the point, its normal or its visibility.

GLSL counterpart: `etc/glslShaders/indirectIllumination/constantAmbient.glsl`.
*/
export class ConstantAmbientProvider extends IndirectIlluminationProvider {
    public constructor() {
        super();
    }

    /** @return the sum of the emissions of the ambient lights of the query */
    public evaluateIrradiance(query: IndirectIlluminationQuery): ColorRgb {
        const lights: List<Light | null> = query.getLights();
        let r = 0.0;
        let g = 0.0;
        let b = 0.0;
        for (let i = 0; i < lights.size(); i++) {
            /// BORROW: element of `lights`; valid in this function
            const lightRef: Light | null = lights.get(i);
            if (lightRef === null || !lightRef.isAmbient()) {
                continue;
            }
            const emission: ColorRgb = lightRef.getEmission();
            r += emission.r();
            g += emission.g();
            b += emission.b();
        }
        return new ColorRgb(r, g, b);
    }

    public getReflectance(): IndirectIlluminationReflectance {
        return IndirectIlluminationReflectance.AMBIENT_COEFFICIENT;
    }

    public includesDirectDiffuse(): boolean {
        return false;
    }

    public getName(): string {
        return "constantAmbient";
    }

    /// OWN (return): new object; the caller owns it
    public copy(): IndirectIlluminationProvider {
        return new ConstantAmbientProvider();
    }
}
