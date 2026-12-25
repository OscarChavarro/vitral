/**
Point in face tests of a `PlanarFace`, on coordinates already projected along
the dominant axis of the face: the one copy of that arithmetic, shared by
`PlanarFace` and by the flat tables of faces that the ray queries read
(`PlanarFaceTable`).

TypeScript adaptation: scalars only, because it runs in the innermost loop of
the queries. A face is given by the array of its vertices and the position of
the first one (cpp: a pointer), and (u, v) is written to uv[0] and uv[1] (cpp:
a `Vector2Dd`).
*/
export class PlanarFaceParametrization {
    public static readonly EPSILON = 1e-6;

    private static determinant(ax: number, ay: number, bx: number, by: number): number {
        return ax * by - ay * bx;
    }

    private static clipToUnitInterval(x: number): number {
        if (x < PlanarFaceParametrization.EPSILON) {
            return PlanarFaceParametrization.EPSILON;
        }
        return x > 1.0 - PlanarFaceParametrization.EPSILON ? 1.0 - PlanarFaceParametrization.EPSILON : x;
    }

    /**
    Barycentric (u, v) of a point in the triangle. Didier Badouel, Graphics
    Gems I, p390
    @param verticesRef the two projected coordinates of each vertex, from offset
    */
    /// BORROW: `verticesRef`, `uvRef`: valid during the call
    public static triangle(
        pointA: number,
        pointB: number,
        verticesRef: Float64Array,
        offset: number,
        uvRef: Float64Array,
    ): boolean {
        const EPSILON = PlanarFaceParametrization.EPSILON;
        const u0 = verticesRef[offset]!;
        const v0 = verticesRef[offset + 1]!;
        const p0x = pointA - u0;
        const p0y = pointB - v0;
        const p1x = verticesRef[offset + 2]! - u0;
        const p1y = verticesRef[offset + 3]! - v0;
        const p2x = verticesRef[offset + 4]! - u0;
        const p2y = verticesRef[offset + 5]! - v0;

        let alpha: number;
        let beta: number;
        if (p1x < -EPSILON || p1x > EPSILON) {
            beta = (p0y * p1x - p0x * p1y) / (p2y * p1x - p2x * p1y);
            if (beta >= 0.0 && beta <= 1.0) {
                alpha = (p0x - beta * p2x) / p1x;
            } else {
                return false;
            }
        } else {
            beta = p0x / p2x;
            if (beta >= 0.0 && beta <= 1.0) {
                alpha = (p0y - beta * p2y) / p1y;
            } else {
                return false;
            }
        }
        uvRef[0] = alpha;
        uvRef[1] = beta;
        return !(alpha < 0.0 || alpha + beta > 1.0);
    }

    /**
    Bi-linear (u, v) of a point in the quadrilateral. Christophe Schlick and
    Gilles Subrenat, "Ray Intersection of Tessellated Surfaces: Quadrangles versus
    Triangles", Graphics Gems V, pages 232-241
    @param verticesRef the two projected coordinates of each vertex, from offset
    */
    /// BORROW: `verticesRef`, `uvRef`: valid during the call
    public static quadrilateral(
        pointA: number,
        pointB: number,
        verticesRef: Float64Array,
        offset: number,
        uvRef: Float64Array,
    ): boolean {
        const EPSILON = PlanarFaceParametrization.EPSILON;
        const Ax = verticesRef[offset]!;
        const Ay = verticesRef[offset + 1]!;
        const Bx = verticesRef[offset + 2]!;
        const By = verticesRef[offset + 3]!;
        const Cx = verticesRef[offset + 4]!;
        const Cy = verticesRef[offset + 5]!;
        const Dx = verticesRef[offset + 6]!;
        const Dy = verticesRef[offset + 7]!;

        const ABx = Bx - Ax;
        const ABy = By - Ay;
        const BCx = Cx - Bx;
        const BCy = Cy - By;
        const CDx = Dx - Cx;
        const CDy = Dy - Cy;
        const ADx = Dx - Ax;
        const ADy = Dy - Ay;
        const AEx = -(CDx + ABx);
        const AEy = -(CDy + ABy);
        const AMx = pointA - Ax;
        const AMy = pointB - Ay;

        let u = -1.0;
        let v = -1.0;
        let isInside = false;
        let a: number;
        let b: number;
        let c: number;

        if (Math.abs(PlanarFaceParametrization.determinant(ABx, ABy, CDx, CDy)) < EPSILON) {
            // AB parallel to CD
            const vx = ABx - CDx;
            const vy = ABy - CDy;
            v =
                PlanarFaceParametrization.determinant(AMx, AMy, vx, vy) /
                PlanarFaceParametrization.determinant(ADx, ADy, vx, vy);
            if (v >= 0.0 && v <= 1.0) {
                b =
                    PlanarFaceParametrization.determinant(ABx, ABy, ADx, ADy) -
                    PlanarFaceParametrization.determinant(AMx, AMy, AEx, AEy);
                c = PlanarFaceParametrization.determinant(AMx, AMy, ADx, ADy);
                u = Math.abs(b) < EPSILON ? -1 : c / b;
                isInside = u >= 0.0 && u <= 1.0;
            }
        } else if (Math.abs(PlanarFaceParametrization.determinant(BCx, BCy, ADx, ADy)) < EPSILON) {
            // AD parallel to BC
            const vx = ADx + BCx;
            const vy = ADy + BCy;
            u =
                PlanarFaceParametrization.determinant(AMx, AMy, vx, vy) /
                PlanarFaceParametrization.determinant(ABx, ABy, vx, vy);
            if (u >= 0.0 && u <= 1.0) {
                b =
                    PlanarFaceParametrization.determinant(ADx, ADy, ABx, ABy) -
                    PlanarFaceParametrization.determinant(AMx, AMy, AEx, AEy);
                c = PlanarFaceParametrization.determinant(AMx, AMy, ABx, ABy);
                v = Math.abs(b) < EPSILON ? -1 : c / b;
                isInside = v >= 0.0 && v <= 1.0;
            }
        } else {
            // General case
            a = PlanarFaceParametrization.determinant(ABx, ABy, AEx, AEy);
            c = -PlanarFaceParametrization.determinant(AMx, AMy, ADx, ADy);
            b =
                PlanarFaceParametrization.determinant(ABx, ABy, ADx, ADy) -
                PlanarFaceParametrization.determinant(AMx, AMy, AEx, AEy);
            a = -0.5 / a;
            b *= a;
            c *= a + a;
            let sqrtDelta = b * b + c;
            if (sqrtDelta >= 0.0) {
                sqrtDelta = Math.sqrt(sqrtDelta);
                u = b - sqrtDelta;
                if (u < 0.0 || u > 1.0) {
                    // To choose u between 0 and 1
                    u = b + sqrtDelta;
                }
                if (u >= 0.0 && u <= 1.0) {
                    v = ADx + u * AEx;
                    if (Math.abs(v) < EPSILON) {
                        v = (AMy - u * ABy) / (ADy + u * AEy);
                    } else {
                        v = (AMx - u * ABx) / v;
                    }
                    isInside = v >= 0.0 && v <= 1.0;
                }
            } else {
                u = v = -1.0;
            }
        }

        uvRef[0] = PlanarFaceParametrization.clipToUnitInterval(u);
        uvRef[1] = PlanarFaceParametrization.clipToUnitInterval(v);
        return isInside;
    }
}
