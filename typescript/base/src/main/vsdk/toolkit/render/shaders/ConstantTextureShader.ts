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
    public shadeLocal(
        info: RayHit,
        _viewX: number,
        _viewY: number,
        _viewZ: number,
        _lights: List<Light>,
        _scene: PreparedSimpleScene,
        surface: SurfaceAppearance,
        _workspace: TraceWorkspace,
    ): Shader.LocalShadingResult {
        const material: SimpleMaterial = surface.getMaterial()!;
        const diffuse: ColorRgb = material.getDiffuseReference();
        let r: number = diffuse.r();
        let g: number = diffuse.g();
        let b: number = diffuse.b();

        const texture: Image | null = surface.getTexture();
        if (texture !== null) {
            const textureColor: ColorRgb = CpuTextureSamplingConfig.sample(texture, info.getU(), 1 - info.getV())!;
            r *= textureColor.r();
            g *= textureColor.g();
            b *= textureColor.b();
        }

        return new Shader.LocalShadingResult(info.getNormal(), new ColorRgb(r, g, b));
    }
}
