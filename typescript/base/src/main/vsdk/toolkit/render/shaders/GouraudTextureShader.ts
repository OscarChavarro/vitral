import type { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { LightingShader } from "./LightingShader.js";

// GLSL analogue: gouraudTexturePixelShader.glsl
export class GouraudTextureShader extends LightingShader {
    public constructor(textureEnabled: boolean);
    public constructor(textureEnabled: boolean, indirectIllumination: IndirectIlluminationComposition);
    public constructor(textureEnabled: boolean, indirectIllumination?: IndirectIlluminationComposition) {
        if (indirectIllumination === undefined) {
            super(true, textureEnabled, false);
        } else {
            super(true, textureEnabled, false, indirectIllumination);
        }
    }
}
