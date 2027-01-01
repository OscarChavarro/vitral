import { ArrayList } from "../../../../../../../java/util/ArrayList.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import type { Vertex2D } from "../../../element/Vertex2D.js";

/**
The 2D clips that do not need the Weiler-Atherton clipper: polygons against a
line, segments and convex polygons against a convex polygon, segments against a
general polygon (with holes, even-odd rule), and conversions to and from
Polygon2D. The discontinuity location, the hidden surface removal and the
leaves of the Doom maps use them. Convex polygons are counter clockwise.
Stateless.
TypeScript: a segment clipped in place (clipSegmentToConvex) is given as two
Vector2Dd that the call overwrites (set); the callers pass copies.
*/
export class PlanarPolygonClipper {
    private static readonly MAXIMUM_CUTS = 512;

    private constructor() {}

    private static cross(a: Vector2Dd, b: Vector2Dd): number {
        return a.x() * b.y() - a.y() * b.x();
    }

    private static distanceToSegment(p: Vector2Dd, a: Vector2Dd, b: Vector2Dd): number {
        const ab = b.subtract(a);
        const lengthSquared = ab.lengthSquared();
        let t = 0.0;
        if (lengthSquared > 0.0) {
            const ap = p.subtract(a);
            t = (ap.x() * ab.x() + ap.y() * ab.y()) / lengthSquared;
            t = t < 0.0 ? 0.0 : t > 1.0 ? 1.0 : t;
        }
        return p.subtract(a.add(ab.multiply(t))).length();
    }

    /** Twice the signed area: positive for a counter clockwise polygon */
    public static doubleSignedArea(polygon: readonly Vector2Dd[]): number {
        let area = 0.0;
        const n = polygon.length;
        for (let i = 0; i < n; i++) {
            area += PlanarPolygonClipper.cross(polygon[i]!, polygon[(i + 1) % n]!);
        }
        return area;
    }

    /** Reverses the polygon when it is clockwise */
    /// BORROW: `polygonRef`: valid during the call
    public static makeCounterClockwise(polygonRef: Vector2Dd[]): void {
        if (PlanarPolygonClipper.doubleSignedArea(polygonRef) >= 0.0) {
            return;
        }
        const n = polygonRef.length;
        for (let i = 0; i < Math.trunc(n / 2); i++) {
            const t = polygonRef[i]!;
            polygonRef[i] = polygonRef[n - 1 - i]!;
            polygonRef[n - 1 - i] = t;
        }
    }

    /**
    Clips the segment ab to the convex polygon (Cyrus-Beck). Returns false
    when nothing of it is left
    */
    public static clipSegmentToConvex(
        convex: readonly Vector2Dd[],
        a: Vector2Dd,
        b: Vector2Dd,
        tolerance: number,
    ): boolean {
        let tIn = 0.0;
        let tOut = 1.0;
        const d = b.subtract(a);
        const n = convex.length;
        for (let i = 0; i < n; i++) {
            const p = convex[i]!;
            const edge = convex[(i + 1) % n]!.subtract(p);
            const edgeLength = edge.length();
            if (edgeLength <= 0.0) {
                continue;
            }
            // Inside is on the left: cross(edge, x - p) >= -tolerance * |edge|
            const f0 = PlanarPolygonClipper.cross(edge, a.subtract(p)) + tolerance * edgeLength;
            const df = PlanarPolygonClipper.cross(edge, d);
            if (df === 0.0) {
                if (f0 < 0.0) {
                    return false;
                }
                continue;
            }
            const t = -f0 / df;
            if (df > 0.0) {
                if (t > tIn) {
                    tIn = t;
                }
            } else if (t < tOut) {
                tOut = t;
            }
            if (tIn > tOut) {
                return false;
            }
        }
        const start = a.add(d.multiply(tIn));
        const end = a.add(d.multiply(tOut));
        a.set(start);
        b.set(end);
        return true;
    }

    /** Sutherland-Hodgman clip of a polygon by a convex polygon */
    /// BORROW: `clippedRef`: valid during the call
    public static clipToConvex(
        subject: readonly Vector2Dd[],
        convex: readonly Vector2Dd[],
        clippedRef: Vector2Dd[],
    ): void {
        let current: Vector2Dd[] = subject.slice();
        const n = convex.length;
        for (let e = 0; e < n && current.length > 0; e++) {
            const p = convex[e]!;
            const edge = convex[(e + 1) % n]!.subtract(p);
            const next: Vector2Dd[] = [];
            const m = current.length;
            for (let i = 0; i < m; i++) {
                const s = current[i]!;
                const t = current[(i + 1) % m]!;
                const fs = PlanarPolygonClipper.cross(edge, s.subtract(p));
                const ft = PlanarPolygonClipper.cross(edge, t.subtract(p));
                if (fs >= 0.0) {
                    next.push(s);
                }
                if (fs >= 0.0 !== ft >= 0.0) {
                    const u = fs / (fs - ft);
                    next.push(s.add(t.subtract(s).multiply(u)));
                }
            }
            current = next;
        }
        clippedRef.length = 0;
        for (let i = 0; i < current.length; i++) {
            clippedRef.push(current[i]!);
        }
    }

    /**
    The part of a convex polygon on the right side of a line, or on it. Without
    corners if it has less than three
    @param tolerance the distance to the line under which a corner is on it
    */
    public static clipToRightSide(
        polygon: ArrayList<Vector2Dd>,
        origin: Vector2Dd,
        direction: Vector2Dd,
        tolerance: number,
    ): ArrayList<Vector2Dd> {
        const result = new ArrayList<Vector2Dd>();
        const length = direction.length();
        if (length === 0.0 || polygon.size() < 3) {
            return new ArrayList<Vector2Dd>(polygon);
        }
        // The signed distance of each vertex to the line: positive on the left side
        const distances = new ArrayList<number>();
        for (let i = 0; i < polygon.size(); i++) {
            const relative = polygon.get(i).subtract(origin);
            const distance = (direction.x() * relative.y() - direction.y() * relative.x()) / length;
            distances.add(Math.abs(distance) < tolerance ? 0.0 : distance);
        }
        for (let i = 0; i < polygon.size(); i++) {
            const next = (i + 1) % polygon.size();
            const here = distances.get(i);
            const there = distances.get(next);
            if (here <= 0.0) {
                result.add(polygon.get(i));
            }
            if ((here < 0.0 && there > 0.0) || (here > 0.0 && there < 0.0)) {
                const t = here / (here - there);
                result.add(polygon.get(i).add(polygon.get(next).subtract(polygon.get(i)).multiply(t)));
            }
        }
        return result.size() >= 3 ? result : new ArrayList<Vector2Dd>();
    }

    /**
    The part of a contour, convex or not, where a*x + b*y + c >= 0. The parts of
    a contour that is not convex are joined by edges over the line
    */
    public static clipToHalfPlane(contour: readonly Vertex2D[], a: number, b: number, c: number): Vector2Dd[] {
        const clipped: Vector2Dd[] = [];
        const n = contour.length;
        for (let i = 0; i < n; i++) {
            const p = contour[i]!;
            const q = contour[(i + 1) % n]!;
            const fp = a * p.getX() + b * p.getY() + c;
            const fq = a * q.getX() + b * q.getY() + c;
            if (fp >= 0.0) {
                clipped.push(new Vector2Dd(p.getX(), p.getY()));
            }
            if (fp >= 0.0 !== fq >= 0.0) {
                const t = fp / (fp - fq);
                clipped.push(new Vector2Dd(p.getX() + t * (q.getX() - p.getX()), p.getY() + t * (q.getY() - p.getY())));
            }
        }
        return clipped;
    }

    /** Whether the segment, inside the convex polygon, lies on one of its edges (on the line of the edge) */
    public static liesOnConvexBoundary(
        convex: readonly Vector2Dd[],
        a: Vector2Dd,
        b: Vector2Dd,
        tolerance: number,
    ): boolean {
        const n = convex.length;
        for (let i = 0; i < n; i++) {
            // The segment lies in the polygon: on the line of an edge means on the edge
            const p = convex[i]!;
            const edge = convex[(i + 1) % n]!.subtract(p);
            const length = edge.length();
            if (
                length > 0.0 &&
                Math.abs(PlanarPolygonClipper.cross(edge, a.subtract(p))) <= tolerance * length &&
                Math.abs(PlanarPolygonClipper.cross(edge, b.subtract(p))) <= tolerance * length
            ) {
                return true;
            }
        }
        return false;
    }

    /** 1 inside, 0 on the boundary (within tolerance), -1 outside; even-odd over all loops */
    public static classifyPoint(polygon: Polygon2D, point: Vector2Dd, tolerance: number): number {
        let inside = false;
        for (let l = 0; l < polygon.getLoops().length; l++) {
            const loop = polygon.getLoops()[l]!.getVertices();
            const n = loop.length;
            if (n < 3) {
                continue;
            }
            for (let i = 0, j = n - 1; i < n; j = i++) {
                const vi = new Vector2Dd(loop[i]!.getX(), loop[i]!.getY());
                const vj = new Vector2Dd(loop[j]!.getX(), loop[j]!.getY());
                if (PlanarPolygonClipper.distanceToSegment(point, vj, vi) <= tolerance) {
                    return 0;
                }
                if (vi.y() > point.y() !== vj.y() > point.y()) {
                    const x = vj.x() + ((point.y() - vj.y()) * (vi.x() - vj.x())) / (vi.y() - vj.y());
                    if (point.x() < x) {
                        inside = !inside;
                    }
                }
            }
        }
        return inside ? 1 : -1;
    }

    /** Whether the polygon has a loop with 3 vertices or more */
    public static hasArea(polygon: Polygon2D): boolean {
        for (let l = 0; l < polygon.getLoops().length; l++) {
            if (polygon.getLoops()[l]!.getVertices().length >= 3) {
                return true;
            }
        }
        return false;
    }

    /**
    The pieces of the segment ab that lie in the closed polygon (inside or
    on its boundary), appended as pairs of points
    */
    /// BORROW: `piecesRef`: valid during the call
    public static clipSegmentToClosedPolygon(
        polygon: Polygon2D,
        a: Vector2Dd,
        b: Vector2Dd,
        tolerance: number,
        piecesRef: Vector2Dd[],
    ): void {
        const d = b.subtract(a);
        const length = d.length();
        if (length <= tolerance) {
            return;
        }
        // Parameters of the crossings with the edges, sorted (insertion sort)
        const cuts = new Float64Array(PlanarPolygonClipper.MAXIMUM_CUTS + 2);
        let numberOfCuts = 0;
        cuts[numberOfCuts++] = 0.0;
        for (let l = 0; l < polygon.getLoops().length; l++) {
            const loop = polygon.getLoops()[l]!.getVertices();
            const n = loop.length;
            if (n < 3) {
                continue;
            }
            for (let i = 0; i < n && numberOfCuts < PlanarPolygonClipper.MAXIMUM_CUTS; i++) {
                const p = new Vector2Dd(loop[i]!.getX(), loop[i]!.getY());
                const q = new Vector2Dd(loop[(i + 1) % n]!.getX(), loop[(i + 1) % n]!.getY());
                const e = q.subtract(p);
                const denominator = PlanarPolygonClipper.cross(d, e);
                if (Math.abs(denominator) <= 1.0e-12 * length * e.length()) {
                    continue;
                }
                const ap = p.subtract(a);
                const t = PlanarPolygonClipper.cross(ap, e) / denominator;
                const u = PlanarPolygonClipper.cross(ap, d) / denominator;
                if (t > 0.0 && t < 1.0 && u >= 0.0 && u <= 1.0) {
                    cuts[numberOfCuts++] = t;
                }
            }
        }
        cuts[numberOfCuts++] = 1.0;
        for (let i = 1; i < numberOfCuts; i++) {
            const t = cuts[i]!;
            let j = i - 1;
            while (j >= 0 && cuts[j]! > t) {
                cuts[j + 1] = cuts[j]!;
                j--;
            }
            cuts[j + 1] = t;
        }

        // Keep the intervals whose midpoint is in the closed polygon, merging neighbors
        let open = false;
        let start = 0.0;
        let end = 0.0;
        for (let i = 0; i + 1 < numberOfCuts; i++) {
            if ((cuts[i + 1]! - cuts[i]!) * length <= 0.0) {
                continue;
            }
            const middle = a.add(d.multiply(0.5 * (cuts[i]! + cuts[i + 1]!)));
            if (PlanarPolygonClipper.classifyPoint(polygon, middle, tolerance) >= 0) {
                if (!open) {
                    open = true;
                    start = cuts[i]!;
                }
                end = cuts[i + 1]!;
            } else if (open) {
                piecesRef.push(a.add(d.multiply(start)));
                piecesRef.push(a.add(d.multiply(end)));
                open = false;
            }
        }
        if (open) {
            piecesRef.push(a.add(d.multiply(start)));
            piecesRef.push(a.add(d.multiply(end)));
        }
    }

    /** Fills a new polygon (one empty loop, as constructed) with one loop of the points */
    /// BORROW: `targetRef`: valid during the call
    public static setPolygon(points: readonly Vector2Dd[], targetRef: Polygon2D): void {
        for (let i = 0; i < points.length; i++) {
            targetRef.addVertex(points[i]!.x(), points[i]!.y());
        }
    }

    /** Fills a new polygon (one empty loop, as constructed) with the loops of source with 3 vertices or more */
    /// BORROW: `targetRef`: valid during the call
    public static copyPolygon(source: Polygon2D, targetRef: Polygon2D): void {
        let first = true;
        for (let l = 0; l < source.getLoops().length; l++) {
            const loop = source.getLoops()[l]!.getVertices();
            if (loop.length < 3) {
                continue;
            }
            if (!first) {
                targetRef.nextLoop();
            }
            first = false;
            for (let i = 0; i < loop.length; i++) {
                targetRef.addVertex(loop[i]!.getX(), loop[i]!.getY());
            }
        }
    }

    /**
    Fills a new polygon with the loops of source cleaned for the
    Weiler-Atherton clipper: without vertices closer than mergeDistance to the
    previous one, without collinear vertices (spikes included), and without
    the loops left with less than 3 vertices or thinner than minimumWidth
    (2 area / perimeter)
    */
    /// BORROW: `targetRef`: valid during the call
    public static sanitizePolygon(
        source: Polygon2D,
        mergeDistance: number,
        minimumWidth: number,
        targetRef: Polygon2D,
    ): void {
        let first = true;
        const loop: Vector2Dd[] = [];
        for (let l = 0; l < source.getLoops().length; l++) {
            const vertices = source.getLoops()[l]!.getVertices();
            loop.length = 0;
            for (let i = 0; i < vertices.length; i++) {
                const p = new Vector2Dd(vertices[i]!.getX(), vertices[i]!.getY());
                if (loop.length === 0 || p.subtract(loop[loop.length - 1]!).length() > mergeDistance) {
                    loop.push(p);
                }
            }
            while (loop.length > 1 && loop[0]!.subtract(loop[loop.length - 1]!).length() <= mergeDistance) {
                loop.pop();
            }
            // Collinear vertices, until none is left
            let removed = true;
            while (removed && loop.length >= 3) {
                removed = false;
                const n = loop.length;
                for (let i = 0; i < n && !removed; i++) {
                    const a = loop[(i + n - 1) % n]!;
                    const b = loop[i]!;
                    const c = loop[(i + 1) % n]!;
                    const ac = c.subtract(a);
                    const acLength = ac.length();
                    const distance =
                        acLength > 0.0
                            ? Math.abs(PlanarPolygonClipper.cross(ac, b.subtract(a))) / acLength
                            : b.subtract(a).length();
                    if (distance <= mergeDistance) {
                        loop.splice(i, 1);
                        removed = true;
                    }
                }
            }
            if (loop.length < 3) {
                continue;
            }
            let perimeter = 0.0;
            const n = loop.length;
            for (let i = 0; i < n; i++) {
                perimeter += loop[(i + 1) % n]!.subtract(loop[i]!).length();
            }
            if (Math.abs(PlanarPolygonClipper.doubleSignedArea(loop)) < minimumWidth * perimeter) {
                continue;
            }
            if (!first) {
                targetRef.nextLoop();
            }
            first = false;
            for (let i = 0; i < n; i++) {
                targetRef.addVertex(loop[i]!.x(), loop[i]!.y());
            }
        }
    }

    private static lexicographicallyBefore(a: Vector2Dd, b: Vector2Dd): boolean {
        return a.x() < b.x() || (a.x() === b.x() && a.y() < b.y());
    }

    /**
    The convex hull of the points, counter clockwise, without collinear
    points (Andrew's monotone chain); fewer than 3 points when they are
    collinear
    */
    /// BORROW: `hullRef`: valid during the call
    public static convexHull(points: readonly Vector2Dd[], hullRef: Vector2Dd[]): void {
        hullRef.length = 0;
        const n = points.length;
        // Bottom-up merge sort by x, then y
        const sorted: Vector2Dd[] = points.slice();
        const buffer: Vector2Dd[] = points.slice();
        for (let width = 1; width < n; width *= 2) {
            for (let low = 0; low < n; low += 2 * width) {
                const middle = low + width < n ? low + width : n;
                const high = low + 2 * width < n ? low + 2 * width : n;
                let i = low;
                let j = middle;
                for (let k = low; k < high; k++) {
                    if (
                        i < middle &&
                        (j >= high || !PlanarPolygonClipper.lexicographicallyBefore(sorted[j]!, sorted[i]!))
                    ) {
                        buffer[k] = sorted[i++]!;
                    } else {
                        buffer[k] = sorted[j++]!;
                    }
                }
            }
            for (let k = 0; k < n; k++) {
                sorted[k] = buffer[k]!;
            }
        }
        if (n < 3) {
            for (let i = 0; i < n; i++) {
                hullRef.push(sorted[i]!);
            }
            return;
        }
        // Lower chain, then upper chain; a point making no left turn is dropped
        const chain: Vector2Dd[] = [];
        for (let pass = 0; pass < 2; pass++) {
            const start = chain.length;
            for (let k = 0; k < n; k++) {
                const p = sorted[pass === 0 ? k : n - 1 - k]!;
                while (
                    chain.length >= start + 2 &&
                    PlanarPolygonClipper.cross(
                        chain[chain.length - 1]!.subtract(chain[chain.length - 2]!),
                        p.subtract(chain[chain.length - 2]!),
                    ) <= 0.0
                ) {
                    chain.pop();
                }
                chain.push(p);
            }
            // The last point of a chain is the first of the other
            chain.pop();
        }
        for (let i = 0; i < chain.length; i++) {
            hullRef.push(chain[i]!);
        }
    }
}
