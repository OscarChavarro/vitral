import type { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { LightingShader } from "./LightingShader.js";

// GLSL analogue: phongTextureBumpPixelShader.glsl
export class PhongTextureBumpShader extends LightingShader {
    public constructor();
    public constructor(indirectIllumination: IndirectIlluminationComposition);
    public constructor(indirectIllumination?: IndirectIlluminationComposition) {
        if (indirectIllumination === undefined) {
            super(true, true, true);
        } else {
            super(true, true, true, indirectIllumination);
        }
    }
}
