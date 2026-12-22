import type { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { LightingShader } from "./LightingShader.js";

// GLSL analogue: phongTextureBumpPixelShader.glsl with texture disabled
export class PhongBumpShader extends LightingShader {
    public constructor();
    public constructor(indirectIllumination: IndirectIlluminationComposition);
    public constructor(indirectIllumination?: IndirectIlluminationComposition) {
        if (indirectIllumination === undefined) {
            super(true, false, true);
        } else {
            super(true, false, true, indirectIllumination);
        }
    }
}
