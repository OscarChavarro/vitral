import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
The central projection of a point onto a plane, for the discontinuity location
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
export class CentralProjection {
    private constructor() {}

    /**
    The point where the line from center through point meets the plane;
    center must be farther from the plane than point, on the same side
    */
    public static project(center: Vector3Dd, point: Vector3Dd, normal: Vector3Dd, constant: number): Vector3Dd {
        const dc = normal.dotProduct(center) + constant;
        const dp = normal.dotProduct(point) + constant;
        const t = dc / (dc - dp);
        return center.add(point.subtract(center).multiply(t));
    }
}
