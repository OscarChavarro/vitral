//= References:                                                             =
//= [SUTH1974b] Sutherland, Ivan E.; Hodgman, Gary W. "Reentrant Polygon  =
//=          Clipping", Communications of the ACM 17(1), 32-42, 1974.     =
//=          DOI: 10.1145/360767.360802.                                  =

import { Math as JavaMath } from "../../../../../../../java/lang/Math.js";
import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";

/**
Clips a convex polygon in space against planes, one after another, with the
algorithm of "Reentrant Polygon Clipping" ([SUTH1974b]): a polygon is the
sequence of its corners, and the same code cuts it by each plane, so any convex
volume is a sequence of calls. It has no limit of corners.

The result of a call is a whole polygon, while the stages of the paper give each
corner to the next one as soon as they have it. `clipToHalfSpace` has a tolerance,
which the paper has not: it is for the programs that divide space many times, as
the cells of a binary space partition and the beams of a beam tracer, where
polygons without area would multiply. `ConvexWindowPolygonClipper` is the same
algorithm for the polygons of the raster, in homogeneous coordinates and with
the attributes of their corners.
Stateless.
*/
export class ReentrantPolygonClipper {
    private constructor() {}

    /**
    The part of a convex polygon in the half-space `normal . p <= distance`
    @param normal a unit vector
    @param tolerance a positive length: a corner nearer than it to the plane is
    on the plane, corners nearer than it to each other are one, and a polygon
    thinner than it has no corners
    */
    public static clipToHalfSpace(
        polygon: ArrayList<Vector3Dd>,
        normal: Vector3Dd,
        distance: number,
        tolerance: number,
    ): ArrayList<Vector3Dd> {
        const kept = new ArrayList<Vector3Dd>(polygon.size() + 1);
        for (let i = 0; i < polygon.size(); i++) {
            const corner = polygon.get(i);
            const next = polygon.get((i + 1) % polygon.size());
            const height = corner.dotProduct(normal) - distance;
            const nextHeight = next.dotProduct(normal) - distance;
            const isInside = height <= tolerance;
            if (isInside) {
                kept.add(corner);
            }
            // An edge that ends on the plane has its corner already
            if (isInside !== nextHeight <= tolerance && JavaMath.min(height, nextHeight) < -tolerance) {
                kept.add(corner.add(next.subtract(corner).multiply(height / (height - nextHeight))));
            }
        }
        const corners = new ArrayList<Vector3Dd>(kept.size());
        for (let i = 0; i < kept.size(); i++) {
            if (kept.get(i).distance(kept.get((i + 1) % kept.size())) > tolerance) {
                corners.add(kept.get(i));
            }
        }
        if (corners.size() < 3 || ReentrantPolygonClipper.isThin(corners, tolerance)) {
            corners.clear();
        }
        return corners;
    }

    private static isThin(polygon: ArrayList<Vector3Dd>, tolerance: number): boolean {
        let doubleArea = new Vector3Dd();
        let longest = 0;
        for (let i = 0; i < polygon.size(); i++) {
            const corner = polygon.get(i).subtract(polygon.get(0));
            const next = polygon.get((i + 1) % polygon.size()).subtract(polygon.get(0));
            doubleArea = doubleArea.add(corner.crossProduct(next));
            longest = JavaMath.max(longest, corner.distance(next));
        }
        return doubleArea.length() <= 2 * tolerance * longest;
    }

    /**
    Keeps the part of the convex polygon where n . p + c >= minimumDistance. It
    has no tolerance, and gives also polygons without area
    */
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
}
