import type { TraceWorkspace } from "../TraceWorkspace.js";

import type { List } from "../../../../java/util/List.js";

import { ColorRgb } from "../../common/color/ColorRgb.js";
import type { Light } from "../../environment/light/Light.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { SurfaceAppearance } from "../../environment/scene/SurfaceAppearance.js";
import { Shader } from "./Shader.js";

// GLSL analogue: constantPixelShader.glsl
export class ConstantShader extends Shader {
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
        const diffuse: ColorRgb = surface.getMaterial()!.getDiffuseReference();
        return new Shader.LocalShadingResult(infoRef.getNormal(), new ColorRgb(diffuse));
    }
}
