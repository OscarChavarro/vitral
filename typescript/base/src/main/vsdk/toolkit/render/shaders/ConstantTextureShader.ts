import type { TraceWorkspace } from "../TraceWorkspace.js";

import type { List } from "../../../../java/util/List.js";

import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import type { Image } from "../../media/image/Image.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { SurfaceAppearance } from "../../environment/scene/SurfaceAppearance.js";
import { Shader } from "./Shader.js";
import { CpuTextureSamplingConfig } from "./CpuTextureSamplingConfig.js";

// GLSL analogue: constantTexturePixelShader.glsl
export class ConstantTextureShader extends Shader {
    /// BORROW: `infoRef`, `_workspaceRef`: valid during the call
    public shadeLocal(
        infoRef: RayHit,
        _viewX: number,
        _viewY: number,
        _viewZ: number,
        _lights: List<Light>,
        _scene: PreparedSimpleScene,
        surface: SurfaceAppearance,
        _workspaceRef: TraceWorkspace,
    ): Shader.LocalShadingResult {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this function
        const materialRef: SimpleMaterial = surface.getMaterial()!;
        const diffuse: ColorRgb = materialRef.getDiffuseReference();
        let r: number = diffuse.r();
        let g: number = diffuse.g();
        let b: number = diffuse.b();

        /// BORROW: result of `SurfaceAppearance.getTexture`; valid in this function
        const textureRef: Image | null = surface.getTexture();
        if (textureRef !== null) {
            const textureColor: ColorRgb = CpuTextureSamplingConfig.sample(
                textureRef,
                infoRef.getU(),
                1 - infoRef.getV(),
            )!;
            r *= textureColor.r();
            g *= textureColor.g();
            b *= textureColor.b();
        }

        return new Shader.LocalShadingResult(infoRef.getNormal(), new ColorRgb(r, g, b));
    }
}
