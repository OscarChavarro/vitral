import type { List } from "../../../../java/util/List.js";

import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Light } from "../../environment/light/Light.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { SurfaceAppearance } from "../../environment/scene/SurfaceAppearance.js";
import type { TraceWorkspace } from "../TraceWorkspace.js";

export abstract class Shader {
    /**
    Light that leaves a surface point towards the viewer, without the
    reflected and transmitted rays.
    @param infoRef the point: position, normal, tangent and texture coordinates
    @param scene the bodies that cast shadows
    @param surface material and maps of the point; the material is not null
    */
    /// BORROW: `infoRef`, `workspaceRef`: valid during the call
    public abstract shadeLocal(
        infoRef: RayHit,
        viewX: number,
        viewY: number,
        viewZ: number,
        lights: List<Light>,
        scene: PreparedSimpleScene,
        surface: SurfaceAppearance,
        workspaceRef: TraceWorkspace,
    ): Shader.LocalShadingResult;
}

export namespace Shader {
    /**
    Port of the Java record `Shader.LocalShadingResult`, including its
    accessors, equality and string form.
    */
    export class LocalShadingResult {
        public constructor(
            private readonly normalValue: Vector3Dd,
            private readonly colorValue: ColorRgb,
        ) {}

        public normal(): Vector3Dd {
            return this.normalValue;
        }

        public color(): ColorRgb {
            return this.colorValue;
        }

        public equals(o: unknown): boolean {
            return (
                o instanceof LocalShadingResult &&
                this.normalValue.equals(o.normalValue) &&
                this.colorValue.equals(o.colorValue)
            );
        }

        public toString(): string {
            return `LocalShadingResult[normal=${this.normalValue.toString()}, color=${this.colorValue.toString()}]`;
        }
    }
}
