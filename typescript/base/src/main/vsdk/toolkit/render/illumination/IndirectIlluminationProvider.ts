import type { ColorRgb } from "../../common/color/ColorRgb.js";
import type { IndirectIlluminationQuery } from "./IndirectIlluminationQuery.js";
import type { IndirectIlluminationReflectance } from "./IndirectIlluminationReflectance.js";

/**
A scheme of indirect illumination (doc/commonMaterialPlan.md, section 4):
the irradiance that reaches a surface point by ways other than the direct
lights sampled by the shader.

Contract:
- `evaluateIrradiance` is in the units of the emission of the lights of the
  scene, so that the contribution of the scheme to the color is
  `getReflectance()` times it, channel by channel, as the direct terms of
  the CPU shaders and of the GLSL programs;
- `includesDirectDiffuse` tells whether that irradiance already carries the
  direct diffuse transport (i.e. a complete radiosity solution), so that
  the shader must not add its own direct diffuse term: every contribution
  is counted exactly once;
- a provider has no state that changes while rendering, so one provider can
  be read from many threads.
*/
export abstract class IndirectIlluminationProvider {
    public abstract evaluateIrradiance(query: IndirectIlluminationQuery): ColorRgb;
    public abstract getReflectance(): IndirectIlluminationReflectance;
    public abstract includesDirectDiffuse(): boolean;
    /** Name of the scheme, which is also the name of its GLSL module */
    public abstract getName(): string;
    /// OWN (return): new object; the caller owns it
    public abstract copy(): IndirectIlluminationProvider;
}
