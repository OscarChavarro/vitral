import type { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { LightingShader } from "./LightingShader.js";

// GLSL analogue: flatPixelShader.glsl
export class FlatShader extends LightingShader {
    public constructor();
    public constructor(indirectIllumination: IndirectIlluminationComposition);
    public constructor(indirectIllumination?: IndirectIlluminationComposition) {
        if (indirectIllumination === undefined) {
            super(true, false, false);
        } else {
            super(true, false, false, indirectIllumination);
        }
    }
}
