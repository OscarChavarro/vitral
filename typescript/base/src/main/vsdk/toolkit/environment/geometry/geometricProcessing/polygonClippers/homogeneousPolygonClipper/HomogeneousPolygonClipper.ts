import { VSDK } from "../../../../../common/VSDK.js";
import type { Vector4Dd } from "../../../../../mathCore/linealAlgebra/Vector4Dd.js";

/**
Port of `vsdk.toolkit.environment.geometry.geometricProcessing.polygonClippers.homogeneousPolygonClipper.HomogeneousPolygonClipper`.

Clipping stage of the viewing pipeline [FOLE1992].6.5: clips points,
segments and polygons given in homogeneous clip coordinates (the result of
the projection matrix of a camera, see `Camera.calculateProjectionMatrix`)
against the six planes `-w <= x, y, z <= w` of the canonical view volume.

Clipping before the perspective division works the same for perspective and
orthogonal cameras, and keeps the parts of a primitive that are behind the
viewer out of the image. Every presentation of 3D primitives over a plane
shares it: the WebGL line renderers (wide lines), the projection of the 2D
gizmos (`Gizmo2DProjector`) and the line drawings (`ClipSpaceLineProjector`,
`HiddenLineRenderer`).
*/
export class HomogeneousPolygonClipper {
    /// Planes a, b, c, d of the view volume: a point is inside a plane when
    /// a*x + b*y + c*z + d*w >= 0
    private static readonly CLIP_PLANES: readonly (readonly number[])[] = [
        [1.0, 0.0, 0.0, 1.0],
        [-1.0, 0.0, 0.0, 1.0],
        [0.0, 1.0, 0.0, 1.0],
        [0.0, -1.0, 0.0, 1.0],
        [0.0, 0.0, 1.0, 1.0],
        [0.0, 0.0, -1.0, 1.0],
    ];

    private constructor() {}

    /**
    @param point point in clip coordinates
    @return true if the point is inside (or over the border of) the view
    volume
    */
    public static contains(point: Vector4Dd): boolean {
        for (const plane of HomogeneousPolygonClipper.CLIP_PLANES) {
            if (HomogeneousPolygonClipper.evaluate(plane, point) < 0.0) {
                return false;
            }
        }
        return true;
    }

    /**
    Clips a segment, one plane after the other (the parametric clipping of
    Cyrus-Beck reduced to the planes of the canonical volume).
    @param start first end point, in clip coordinates
    @param end second end point, in clip coordinates
    @return the two end points of the part of the segment inside the view
    volume, or null if no part of it is inside
    */
    public static clipSegment(start: Vector4Dd, end: Vector4Dd): Vector4Dd[] | null {
        let clippedStart = start;
        let clippedEnd = end;

        for (const plane of HomogeneousPolygonClipper.CLIP_PLANES) {
            const d0 = HomogeneousPolygonClipper.evaluate(plane, clippedStart);
            const d1 = HomogeneousPolygonClipper.evaluate(plane, clippedEnd);

            if (d0 < 0.0 && d1 < 0.0) {
                return null;
            }
            if (d0 < 0.0 || d1 < 0.0) {
                const denominator = d0 - d1;
                if (Math.abs(denominator) < VSDK.EPSILON) {
                    return null;
                }
                const intersection = HomogeneousPolygonClipper.interpolate(clippedStart, clippedEnd, d0 / denominator);
                if (d0 < 0.0) {
                    clippedStart = intersection;
                } else {
                    clippedEnd = intersection;
                }
            }
        }
        return [clippedStart, clippedEnd];
    }

    /**
    Clips a simple polygon (convex or not) with the algorithm of
    Sutherland-Hodgman.
    @param polygon vertices, in order, in clip coordinates
    @return the vertices of the part of the polygon inside the view volume,
    empty if it has less than 3 vertices
    */
    public static clipPolygon(polygon: readonly Vector4Dd[]): Vector4Dd[] {
        let result: readonly Vector4Dd[] = polygon;

        for (const plane of HomogeneousPolygonClipper.CLIP_PLANES) {
            result = HomogeneousPolygonClipper.clipPolygonByPlane(result, plane);
            if (result.length < 3) {
                return [];
            }
        }
        return [...result];
    }

    /**
    The part of a polygon where a*x + b*y + c*z + d*w >= 0
    @param planeRef the four coefficients of the plane
    */
    /// BORROW: `planeRef`: valid during the call
    public static clipPolygonByPlane(polygon: readonly Vector4Dd[], planeRef: readonly number[]): Vector4Dd[] {
        const result: Vector4Dd[] = [];
        const n = polygon.length;

        for (let i = 0; i < n; i++) {
            const current = polygon[i]!;
            const next = polygon[(i + 1) % n]!;
            const dc = HomogeneousPolygonClipper.evaluate(planeRef, current);
            const dn = HomogeneousPolygonClipper.evaluate(planeRef, next);

            if (dc >= 0.0) {
                result.push(current);
            }
            if (dc >= 0.0 !== dn >= 0.0) {
                result.push(HomogeneousPolygonClipper.interpolate(current, next, dc / (dc - dn)));
            }
        }
        return result;
    }

    private static interpolate(a: Vector4Dd, b: Vector4Dd, t: number): Vector4Dd {
        return a.multiply(1.0 - t).add(b.multiply(t));
    }

    /// BORROW: `planeRef`: valid during the call
    private static evaluate(planeRef: readonly number[], point: Vector4Dd): number {
        return (
            planeRef[0]! * point.x() + planeRef[1]! * point.y() + planeRef[2]! * point.z() + planeRef[3]! * point.w()
        );
    }
}
