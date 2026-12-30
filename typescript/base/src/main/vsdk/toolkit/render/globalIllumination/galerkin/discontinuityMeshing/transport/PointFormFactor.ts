import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Analytic, unoccluded form factor from a point with a normal to a triangle
that emits from its front side (Lambert's contour integral,
F = 1 / (2 pi) sum over the edges of beta_i n . (R_i x R_i+1) / |R_i x R_i+1|).
The part of the triangle behind the tangent plane of the point is clipped
away first. Stateless.
TypeScript: the arc cosine is the host's Math.acos, which may differ from the
C library's in the last bit.
*/
export class PointFormFactor {
    private constructor() {}

    /**
    @param point the receiving point
    @param normal its unit normal
    @param verticesRef the triangle
    @param sourceNormal the unit normal of the triangle, the side it emits to
    */
    /// BORROW: `verticesRef`: valid during the call
    public static toTriangle(
        point: Vector3Dd,
        normal: Vector3Dd,
        verticesRef: readonly Vector3Dd[],
        sourceNormal: Vector3Dd,
    ): number {
        // The point must be in front of the source
        if (sourceNormal.dotProduct(point.subtract(verticesRef[0]!)) <= 0.0) {
            return 0.0;
        }
        // Clip the triangle to the half space in front of the point's tangent plane
        const clipped: Vector3Dd[] = [];
        for (let i = 0; i < 3; i++) {
            const s = verticesRef[i]!;
            const t = verticesRef[(i + 1) % 3]!;
            const fs = normal.dotProduct(s.subtract(point));
            const ft = normal.dotProduct(t.subtract(point));
            if (fs >= 0.0) {
                clipped.push(s);
            }
            if (fs >= 0.0 !== ft >= 0.0) {
                clipped.push(s.add(t.subtract(s).multiply(fs / (fs - ft))));
            }
        }
        const n = clipped.length;
        if (n < 3) {
            return 0.0;
        }
        let sum = 0.0;
        for (let i = 0; i < n; i++) {
            const a = clipped[i]!.subtract(point);
            const b = clipped[(i + 1) % n]!.subtract(point);
            const la = a.length();
            const lb = b.length();
            if (la <= 0.0 || lb <= 0.0) {
                continue;
            }
            const cross = a.crossProduct(b);
            const crossLength = cross.length();
            if (crossLength <= 0.0) {
                continue;
            }
            let cosine = a.dotProduct(b) / (la * lb);
            cosine = cosine > 1.0 ? 1.0 : cosine < -1.0 ? -1.0 : cosine;
            sum += (Math.acos(cosine) * normal.dotProduct(cross)) / crossLength;
        }
        const formFactor = Math.abs(sum) / (2.0 * Math.PI);
        return formFactor > 1.0 ? 1.0 : formFactor;
    }
}
