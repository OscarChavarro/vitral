import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Ray } from "../geometry/element/Ray.js";
import { Light } from "./Light.js";

/** Light with no finite position, whose stored position is its direction. */
export class DirectionalLight extends Light {
    public constructor(direction: Vector3Dd, emission: ColorRgb) {
        super(direction.normalized(), emission);
    }

    public override getDirectionAndDistance(_surfacePoint: Vector3Dd): Light.LightDirection {
        const direction = this.getPosition();
        return new Light.LightDirection(
            new Vector3Dd(-direction.x(), -direction.y(), -direction.z()),
            Number.POSITIVE_INFINITY,
        );
    }

    /// BORROW: `_lightSourceRayRef`: valid during the call
    public override evaluateLightResponseFactor(_lightSourceRayRef: Ray): number {
        return 1.0;
    }

    /// OWN (return): new object; the caller owns it
    public override copy(): Light {
        /// OWN: returned to the caller
        const copy = new DirectionalLight(this.getPosition(), this.getEmission());
        copy.setId(this.getId());
        copy.setName(this.getName());
        return copy;
    }
}
