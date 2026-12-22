import type { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { LightingShader } from "./LightingShader.js";

// GLSL analogue: flatTexturedPixelShader.glsl
export class FlatTexturedShader extends LightingShader {
    public constructor();
    public constructor(indirectIllumination: IndirectIlluminationComposition);
    public constructor(indirectIllumination?: IndirectIlluminationComposition) {
        if (indirectIllumination === undefined) {
            super(true, true, false);
        } else {
            super(true, true, false, indirectIllumination);
        }
    }
}
