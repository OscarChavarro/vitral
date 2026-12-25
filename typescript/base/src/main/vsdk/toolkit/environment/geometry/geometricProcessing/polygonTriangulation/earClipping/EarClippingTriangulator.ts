import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import type { Polygon2D } from "../../../surface/polygon/Polygon2D.js";
import { PolygonTriangulation } from "../PolygonTriangulation.js";
import type { PolygonTriangulator } from "../PolygonTriangulator.js";
import { TriangulationConstraints } from "../TriangulationConstraints.js";
import { _ConstrainedFaceTriangulator } from "../basicTriangulationRoutines/_ConstrainedFaceTriangulator.js";
import { _TriangulationBuilder } from "../basicTriangulationRoutines/_TriangulationBuilder.js";
import type { _FilledRegion } from "../basicTriangulationRoutines/contourHierarchy/_FilledRegion.js";
import { _FilledRegionFinder } from "../basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.js";
import type { _IndexedVertex } from "../basicTriangulationRoutines/contourHierarchy/_IndexedVertex.js";

/**
Ear clipping [MEIS1975]. The holes are joined first to the outer contour with
bridges [EBER2002], and then the ears of the resulting contour are cut one by
one. It does not add vertices. The contours of the polygon must not cross,
overlap or touch each other, or themselves: a VSDKFatalException is thrown if
that does not allow to finish, but not all the invalid polygons are detected.

It is simpler than the MonotoneDecompositionTriangulator, but it is slower with
many vertices: up to O(n^3) against O(n log* n).
*/
export class EarClippingTriangulator implements PolygonTriangulator {
    private static readonly EPSILON = 1e-9;

    /// BORROW: `inputRef`: valid during the call
    private triangulatePolygon(inputRef: Polygon2D): PolygonTriangulation {
        const triangles: EarClippingTriangulator.Triangle[] = [];
        this.triangulate(inputRef, triangles);

        const triangulation = new PolygonTriangulation(inputRef);
        for (const triangle of triangles) {
            triangulation.addTriangle(triangle.getPoint0(), triangle.getPoint1(), triangle.getPoint2());
        }
        _TriangulationBuilder.markEdges(triangulation, []);
        return triangulation;
    }

    public triangulate(input: Polygon2D): PolygonTriangulation;
    /**
    The interior is divided in faces along the segments, and each face is
    triangulated. Parts of segments that do not separate two faces, and points
    inside of a face, are ignored.
    */
    public triangulate(input: Polygon2D, constraints: TriangulationConstraints): PolygonTriangulation;
    /**
    @param output receives the triangles, instead of its previous content
    @returns number of triangles
    */
    public triangulate(input: Polygon2D, output: EarClippingTriangulator.Triangle[]): number;
    public triangulate(
        input: Polygon2D,
        output?: EarClippingTriangulator.Triangle[] | TriangulationConstraints,
    ): PolygonTriangulation | number {
        if (output === undefined) {
            return this.triangulatePolygon(input);
        }
        if (output instanceof TriangulationConstraints) {
            if (output.isEmpty()) {
                return this.triangulatePolygon(input);
            }
            return _ConstrainedFaceTriangulator.triangulate(this, input, output);
        }

        output.length = 0;
        for (const region of _FilledRegionFinder.find(input)) {
            if (!EarClippingTriangulator.triangulateFilledRegion(region, output)) {
                output.length = 0;
                throw new VSDKFatalException("The polygon has contours that cross, overlap or touch");
            }
        }
        return output.length;
    }

    private static triangulateFilledRegion(region: _FilledRegion, output: EarClippingTriangulator.Triangle[]): boolean {
        let polygon = region.getOuter();
        const remaining = [...region.getHoles()];
        while (remaining.length > 0) {
            const index = this.findRightmostHoleIndex(remaining),
                hole = remaining.splice(index, 1)[0]!;
            const merged = this.bridgeHoleIntoPolygon(polygon, hole, remaining);
            if (merged === null) return false;
            polygon = merged;
        }
        return this.earClipSimplePolygon(polygon, output);
    }

    private static findRightmostHoleIndex(holes: _IndexedVertex[][]): number {
        let best = 0,
            vertex: _IndexedVertex | null = null;
        for (let i = 0; i < holes.length; i++) {
            const candidate = holes[i]![this.findRightmostVertexIndex(holes[i]!)]!;
            if (
                vertex === null ||
                candidate.getX() > vertex.getX() + this.EPSILON ||
                (Math.abs(candidate.getX() - vertex.getX()) <= this.EPSILON && candidate.getY() < vertex.getY())
            ) {
                vertex = candidate;
                best = i;
            }
        }
        return best;
    }

    private static bridgeHoleIntoPolygon(
        polygon: _IndexedVertex[],
        hole: _IndexedVertex[],
        remaining: _IndexedVertex[][],
    ): _IndexedVertex[] | null {
        const h = this.findRightmostVertexIndex(hole),
            p = this.findVisibleBridgeVertex(polygon, hole, h, remaining);
        if (p < 0) return null;
        return _FilledRegionFinder.removeConsecutiveDuplicates([
            ...polygon.slice(0, p + 1),
            hole[h]!,
            ...hole.slice(h + 1),
            ...hole.slice(0, h),
            hole[h]!,
            ...polygon.slice(p),
        ]);
    }

    private static findVisibleBridgeVertex(
        polygon: _IndexedVertex[],
        hole: _IndexedVertex[],
        h: number,
        remaining: _IndexedVertex[][],
    ): number {
        const a = hole[h]!;
        let best = -1,
            distance = Infinity;
        for (let i = 0; i < polygon.length; i++) {
            const b = polygon[i]!;
            if (!this.startsInsidePolygon(polygon, i, a)) continue;
            if (this.segmentCrossesBoundary(a, b, polygon, i, hole, h)) continue;
            if (remaining.some((other) => this.segmentCrossesAnyEdge(a, b, other, -1))) continue;
            const x = (a.getX() + b.getX()) / 2,
                y = (a.getY() + b.getY()) / 2;
            if (!_FilledRegionFinder.containsPoint(polygon, x, y) || _FilledRegionFinder.containsPoint(hole, x, y))
                continue;
            const d = this.squaredDistance(a, b);
            if (d < distance) {
                distance = d;
                best = i;
            }
        }
        return best;
    }

    /**
    A vertex with a previous bridge is repeated in the polygon. Each copy has
    its own piece of the interior around it, so the new bridge has to leave
    from the copy whose piece it goes through. The polygon is
    counterclockwise.
    */
    private static startsInsidePolygon(polygon: _IndexedVertex[], index: number, target: _IndexedVertex): boolean {
        const previous = polygon[(index + polygon.length - 1) % polygon.length]!,
            current = polygon[index]!,
            next = polygon[(index + 1) % polygon.length]!;
        const leftOfNext = this.cross(current, next, target) > this.EPSILON;
        const leftOfPrevious = this.cross(previous, current, target) > this.EPSILON;
        if (this.cross(previous, current, next) >= 0) return leftOfNext && leftOfPrevious;
        return leftOfNext || leftOfPrevious;
    }

    private static segmentCrossesBoundary(
        a: _IndexedVertex,
        b: _IndexedVertex,
        polygon: _IndexedVertex[],
        p: number,
        hole: _IndexedVertex[],
        h: number,
    ): boolean {
        return this.segmentCrossesAnyEdge(a, b, polygon, p) || this.segmentCrossesAnyEdge(a, b, hole, h);
    }

    private static segmentCrossesAnyEdge(
        a: _IndexedVertex,
        b: _IndexedVertex,
        boundary: _IndexedVertex[],
        allowed: number,
    ): boolean {
        for (let i = 0; i < boundary.length; i++) {
            const start = boundary[i]!,
                end = boundary[(i + 1) % boundary.length]!;
            if (
                !_FilledRegionFinder.samePoint(a, start) &&
                !_FilledRegionFinder.samePoint(b, start) &&
                _FilledRegionFinder.pointOnSegment(start.getX(), start.getY(), a, b)
            )
                return true;
            if (
                allowed >= 0 &&
                (start.getOriginalIndex() === boundary[allowed]!.getOriginalIndex() ||
                    end.getOriginalIndex() === boundary[allowed]!.getOriginalIndex())
            )
                continue;
            if (this.segmentsIntersectProperly(a, b, start, end)) return true;
        }
        return false;
    }

    private static earClipSimplePolygon(
        polygon: _IndexedVertex[],
        output: EarClippingTriangulator.Triangle[],
    ): boolean {
        const work = _FilledRegionFinder.removeConsecutiveDuplicates(polygon);
        this.simplifyCollinearVertices(work);
        if (work.length < 3) return true;
        if (_FilledRegionFinder.signedArea(work) < 0) work.reverse();
        let guard = work.length * work.length;
        while (work.length > 3 && guard-- > 0) {
            let clipped = false;
            for (let i = 0; i < work.length; i++) {
                const previous = work[(i + work.length - 1) % work.length]!,
                    current = work[i]!,
                    next = work[(i + 1) % work.length]!;
                if (
                    this.cross(previous, current, next) <= this.EPSILON ||
                    this.hasRepeatedVertex(previous, current, next)
                )
                    continue;
                let contains = false;
                for (let j = 0; j < work.length; j++) {
                    if (j === i || j === (i + 1) % work.length || j === (i + work.length - 1) % work.length) continue;
                    if (this.pointInTriangle(previous, current, next, work[j]!)) {
                        contains = true;
                        break;
                    }
                }
                if (contains) continue;
                output.push(
                    new EarClippingTriangulator.Triangle(
                        previous.getOriginalIndex(),
                        current.getOriginalIndex(),
                        next.getOriginalIndex(),
                    ),
                );
                work.splice(i, 1);
                this.simplifyCollinearVertices(work);
                clipped = true;
                break;
            }
            if (!clipped) return false;
        }
        if (
            work.length === 3 &&
            !this.hasRepeatedVertex(work[0]!, work[1]!, work[2]!) &&
            Math.abs(this.cross(work[0]!, work[1]!, work[2]!)) > this.EPSILON
        ) {
            output.push(
                new EarClippingTriangulator.Triangle(
                    work[0]!.getOriginalIndex(),
                    work[1]!.getOriginalIndex(),
                    work[2]!.getOriginalIndex(),
                ),
            );
            return true;
        }
        return work.length < 3;
    }

    private static hasRepeatedVertex(a: _IndexedVertex, b: _IndexedVertex, c: _IndexedVertex): boolean {
        return (
            a.getOriginalIndex() === b.getOriginalIndex() ||
            b.getOriginalIndex() === c.getOriginalIndex() ||
            a.getOriginalIndex() === c.getOriginalIndex()
        );
    }

    private static simplifyCollinearVertices(polygon: _IndexedVertex[]): void {
        let removed: boolean;
        do {
            removed = false;
            if (polygon.length <= 3) return;
            for (let i = 0; i < polygon.length; i++) {
                const a = polygon[(i + polygon.length - 1) % polygon.length]!,
                    b = polygon[i]!,
                    c = polygon[(i + 1) % polygon.length]!;
                if (_FilledRegionFinder.samePoint(a, b) || _FilledRegionFinder.samePoint(b, c)) {
                    polygon.splice(i, 1);
                    removed = true;
                    break;
                }
            }
        } while (removed);
    }

    private static findRightmostVertexIndex(contour: _IndexedVertex[]): number {
        let best = 0;
        for (let i = 1; i < contour.length; i++)
            if (
                contour[i]!.getX() > contour[best]!.getX() + this.EPSILON ||
                (Math.abs(contour[i]!.getX() - contour[best]!.getX()) <= this.EPSILON &&
                    contour[i]!.getY() < contour[best]!.getY())
            )
                best = i;
        return best;
    }

    private static pointInTriangle(
        a: _IndexedVertex,
        b: _IndexedVertex,
        c: _IndexedVertex,
        p: _IndexedVertex,
    ): boolean {
        if (
            _FilledRegionFinder.samePoint(a, p) ||
            _FilledRegionFinder.samePoint(b, p) ||
            _FilledRegionFinder.samePoint(c, p)
        )
            return false;
        const ab = this.cross(a, b, p),
            bc = this.cross(b, c, p),
            ca = this.cross(c, a, p);
        return !(
            (ab < -this.EPSILON || bc < -this.EPSILON || ca < -this.EPSILON) &&
            (ab > this.EPSILON || bc > this.EPSILON || ca > this.EPSILON)
        );
    }

    private static cross(a: _IndexedVertex, b: _IndexedVertex, c: _IndexedVertex): number {
        return (b.getX() - a.getX()) * (c.getY() - a.getY()) - (b.getY() - a.getY()) * (c.getX() - a.getX());
    }

    private static squaredDistance(a: _IndexedVertex, b: _IndexedVertex): number {
        const x = a.getX() - b.getX(),
            y = a.getY() - b.getY();
        return x * x + y * y;
    }

    private static segmentsIntersectProperly(
        a: _IndexedVertex,
        b: _IndexedVertex,
        c: _IndexedVertex,
        d: _IndexedVertex,
    ): boolean {
        if (
            _FilledRegionFinder.samePoint(a, c) ||
            _FilledRegionFinder.samePoint(a, d) ||
            _FilledRegionFinder.samePoint(b, c) ||
            _FilledRegionFinder.samePoint(b, d)
        )
            return false;
        const ac = this.cross(a, b, c),
            ad = this.cross(a, b, d),
            ca = this.cross(c, d, a),
            cb = this.cross(c, d, b);
        if ([ac, ad, ca, cb].every((x) => Math.abs(x) <= this.EPSILON))
            return (
                this.rangesOverlap(a.getX(), b.getX(), c.getX(), d.getX()) &&
                this.rangesOverlap(a.getY(), b.getY(), c.getY(), d.getY())
            );
        return (
            ((ac > this.EPSILON && ad < -this.EPSILON) || (ac < -this.EPSILON && ad > this.EPSILON)) &&
            ((ca > this.EPSILON && cb < -this.EPSILON) || (ca < -this.EPSILON && cb > this.EPSILON))
        );
    }

    private static rangesOverlap(a0: number, a1: number, b0: number, b1: number): boolean {
        return (
            Math.max(Math.min(a0, a1), Math.min(b0, b1)) <= Math.min(Math.max(a0, a1), Math.max(b0, b1)) + this.EPSILON
        );
    }
}

export namespace EarClippingTriangulator {
    /**
    Resulting triangle. The three fields are 0-based indices into the input
    polygon vertices, taken in the order the contours are traversed (all loops
    concatenated, first loop first).
    */
    export class Triangle {
        public constructor(
            private readonly point0: number,
            private readonly point1: number,
            private readonly point2: number,
        ) {}

        public getPoint0(): number {
            return this.point0;
        }

        public getPoint1(): number {
            return this.point1;
        }

        public getPoint2(): number {
            return this.point2;
        }
    }
}
