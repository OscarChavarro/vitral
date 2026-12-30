import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
The 3D operations of the discontinuity location: clipping a convex polygon
by a half space, and the central projection of a point onto a plane
([ATHE1978]): from a source vertex through an occluder point (VE events,
shadow of the occluder), or from a source point through an occluder vertex
(EV events). A plane is n . p + c = 0, with signed distance n . p + c.
Stateless.
*/
export class CentralProjection {
    private constructor() {}

    /** Keeps the part of the convex polygon where n . p + c >= minimumDistance */
    /// BORROW: `clippedRef`: valid during the call
    public static clipByPlane(
        polygon: readonly Vector3Dd[],
        normal: Vector3Dd,
        constant: number,
        minimumDistance: number,
        clippedRef: Vector3Dd[],
    ): void {
        clippedRef.length = 0;
        const n = polygon.length;
        for (let i = 0; i < n; i++) {
            const s = polygon[i]!;
            const t = polygon[(i + 1) % n]!;
            const fs = normal.dotProduct(s) + constant - minimumDistance;
            const ft = normal.dotProduct(t) + constant - minimumDistance;
            if (fs >= 0.0) {
                clippedRef.push(s);
            }
            if (fs >= 0.0 !== ft >= 0.0) {
                const u = fs / (fs - ft);
                clippedRef.push(s.add(t.subtract(s).multiply(u)));
            }
        }
    }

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
