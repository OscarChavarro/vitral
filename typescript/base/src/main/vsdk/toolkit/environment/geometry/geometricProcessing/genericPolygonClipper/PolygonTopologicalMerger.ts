import { Vertex2D } from "../../element/Vertex2D.js";
import { Polygon2D } from "../../surface/polygon/Polygon2D.js";
import type { _Polygon2DContour } from "../../surface/polygon/_Polygon2DContour.js";
import { Double } from "../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";
import { HashMap } from "../../../../../../java/util/HashMap.js";
import { HashMapIterationOrder } from "../../../../common/dataStructures/HashMapIterationOrder.js";

/**
 * Post-processes polygon boolean outputs to reduce topological redundancy.
 *
 * This merger performs lightweight canonicalization:
 * - drops empty contours
 * - removes consecutive duplicate vertices
 * - removes collinear vertices
 * - removes duplicated contours (cyclic, with the same orientation: the
 *   opposite one is a hole, and cancels its filling)
 * - welds contours with edges in common
 */
export class PolygonTopologicalMerger {
    private static readonly DEFAULT_EPSILON = 1e-9;

    /** Java overloads `mergeInPlace(Polygon2D)` and `mergeInPlace(Polygon2D, double)`. */
    /// BORROW: `polygonRef`: valid during the call
    public mergeInPlace(
        polygonRef: Polygon2D | null,
        epsilon: number = PolygonTopologicalMerger.DEFAULT_EPSILON,
    ): void {
        let i: number;
        let canonicalContours: Vertex2D[][];

        if (polygonRef === null) {
            return;
        }

        canonicalContours = [];
        const contourBins = new Map<number, number[]>();
        const unindexedContours: number[] = [];
        for (i = 0; i < polygonRef.getLoops().length; ++i) {
            const contour = polygonRef.getLoops()[i]!;
            const normalized = PolygonTopologicalMerger.normalizeContour(contour, epsilon);
            if (normalized.length < 3) {
                continue;
            }

            let minX = normalized[0]!.getX();
            for (let j = 1; j < normalized.length; ++j) {
                if (normalized[j]!.getX() < minX) {
                    minX = normalized[j]!.getX();
                }
            }
            const cell = epsilon > 0 ? minX / epsilon : 0;
            // Outside this range floating-point bin numbers can no longer resolve
            // adjacent cells reliably. Compare those contours without an index.
            const indexed = epsilon > 0 && cell > -1.0e15 && cell < 1.0e15;
            const bin = indexed ? Math.floor(cell) : 0;
            let duplicate = false;
            if (indexed) {
                for (let offset = -2; offset <= 2 && !duplicate; ++offset) {
                    /// BORROW: element of `contourBins`; valid in this function
                    const indicesRef = contourBins.get(bin + offset);
                    if (indicesRef === undefined) {
                        continue;
                    }
                    for (let j = 0; j < indicesRef.length; ++j) {
                        if (
                            PolygonTopologicalMerger.areEquivalentContours(
                                canonicalContours[indicesRef[j]!]!,
                                normalized,
                                epsilon,
                            )
                        ) {
                            duplicate = true;
                            break;
                        }
                    }
                }
                for (let j = 0; j < unindexedContours.length && !duplicate; ++j) {
                    duplicate = PolygonTopologicalMerger.areEquivalentContours(
                        canonicalContours[unindexedContours[j]!]!,
                        normalized,
                        epsilon,
                    );
                }
            } else {
                for (let j = 0; j < canonicalContours.length && !duplicate; ++j) {
                    duplicate = PolygonTopologicalMerger.areEquivalentContours(
                        canonicalContours[j]!,
                        normalized,
                        epsilon,
                    );
                }
            }
            if (!duplicate) {
                const index = canonicalContours.length;
                canonicalContours.push(normalized);
                if (indexed) {
                    /// BORROW: element of `contourBins`; valid in this function
                    const indicesRef = contourBins.get(bin);
                    if (indicesRef !== undefined) {
                        indicesRef.push(index);
                    } else {
                        const values: number[] = [];
                        values.push(index);
                        contourBins.set(bin, values);
                    }
                } else {
                    unindexedContours.push(index);
                }
            }
        }
        canonicalContours = PolygonTopologicalMerger.weldInternalEdges(canonicalContours, epsilon);

        /// OWN: released at the end of this function
        const merged = new Polygon2D();
        merged.getLoops().length = 0;
        for (i = 0; i < canonicalContours.length; ++i) {
            const contour = canonicalContours[i]!;
            merged.nextLoop();
            for (const v of contour) {
                merged.addVertex(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
            }
        }

        if (merged.getLoops().length === 0) {
            merged.nextLoop();
        }

        polygonRef.setLoops(merged.getLoops());
    }

    /// BORROW: `contourRef`: valid during the call
    private static normalizeContour(contourRef: _Polygon2DContour, epsilon: number): Vertex2D[] {
        let i: number;

        const input = contourRef.getVertices();
        const withoutDuplicates: Vertex2D[] = [];
        for (i = 0; i < input.length; ++i) {
            const v = input[i]!;
            if (
                withoutDuplicates.length === 0 ||
                !PolygonTopologicalMerger.samePoint(withoutDuplicates[withoutDuplicates.length - 1]!, v, epsilon)
            ) {
                withoutDuplicates.push(PolygonTopologicalMerger.copyVertex(v));
            }
        }

        if (
            withoutDuplicates.length > 1 &&
            PolygonTopologicalMerger.samePoint(
                withoutDuplicates[0]!,
                withoutDuplicates[withoutDuplicates.length - 1]!,
                epsilon,
            )
        ) {
            withoutDuplicates.splice(withoutDuplicates.length - 1, 1);
        }

        const simplified: Vertex2D[] = [];
        for (i = 0; i < withoutDuplicates.length; ++i) {
            const prev = withoutDuplicates[(i - 1 + withoutDuplicates.length) % withoutDuplicates.length]!;
            const cur = withoutDuplicates[i]!;
            const next = withoutDuplicates[(i + 1) % withoutDuplicates.length]!;
            if (withoutDuplicates.length >= 3 && PolygonTopologicalMerger.areCollinear(prev, cur, next, epsilon)) {
                continue;
            }
            simplified.push(PolygonTopologicalMerger.copyVertex(cur));
        }

        return simplified;
    }

    private static areEquivalentContours(a: Vertex2D[], b: Vertex2D[], epsilon: number): boolean {
        let start: number;
        let i: number;

        if (a.length !== b.length) {
            return false;
        }
        const n = a.length;
        if (n === 0) {
            return true;
        }

        for (start = 0; start < n; ++start) {
            if (!PolygonTopologicalMerger.samePoint(a[0]!, b[start]!, epsilon)) {
                continue;
            }

            let forward = true;
            for (i = 0; i < n; ++i) {
                if (!PolygonTopologicalMerger.samePoint(a[i]!, b[(start + i) % n]!, epsilon)) {
                    forward = false;
                    break;
                }
            }
            if (forward) {
                return true;
            }
        }
        return false;
    }

    private static copyVertex(v: Vertex2D): Vertex2D {
        return new Vertex2D(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
    }

    private static samePoint(a: Vertex2D, b: Vertex2D, epsilon: number): boolean {
        return Math.abs(a.getX() - b.getX()) <= epsilon && Math.abs(a.getY() - b.getY()) <= epsilon;
    }

    private static areCollinear(a: Vertex2D, b: Vertex2D, c: Vertex2D, epsilon: number): boolean {
        const abx = b.getX() - a.getX();
        const aby = b.getY() - a.getY();
        const bcx = c.getX() - b.getX();
        const bcy = c.getY() - b.getY();
        const cross = abx * bcy - aby * bcx;
        return Math.abs(cross) <= epsilon;
    }

    private static weldInternalEdges(contours: Vertex2D[][], epsilon: number): Vertex2D[][] {
        let i: number;
        let j: number;

        const segments: _Segment2D[] = [];
        for (i = 0; i < contours.length; ++i) {
            const contour = contours[i]!;
            for (j = 0; j < contour.length; ++j) {
                const a = contour[j]!;
                const b = contour[(j + 1) % contour.length]!;
                if (PolygonTopologicalMerger.samePoint(a, b, epsilon)) {
                    continue;
                }
                segments.push(
                    new _Segment2D(PolygonTopologicalMerger.copyVertex(a), PolygonTopologicalMerger.copyVertex(b)),
                );
            }
        }
        if (segments.length === 0) {
            return contours;
        }

        /// OWN: released at the end of this function
        const signedUsage = new _SignedUsageMap();
        PolygonTopologicalMerger.splitAndAccumulateSegments(segments, epsilon, signedUsage);

        const boundaryEdges: _DirectedEdge[] = [];
        for (const e of signedUsage.entrySet()) {
            const balance = e.value;
            if (balance === 0) {
                continue;
            }
            if (balance > 0) {
                boundaryEdges.push(new _DirectedEdge(e.key.getStart(), e.key.getEnd()));
            } else {
                boundaryEdges.push(new _DirectedEdge(e.key.getEnd(), e.key.getStart()));
            }
        }
        if (boundaryEdges.length === 0) {
            return [];
        }

        return PolygonTopologicalMerger.extractLoopsFromBoundaryEdges(boundaryEdges, epsilon);
    }

    /// BORROW: `signedUsageRef`: valid during the call
    private static splitAndAccumulateSegments(
        segments: _Segment2D[],
        epsilon: number,
        signedUsageRef: _SignedUsageMap,
    ): void {
        let i: number;
        let j: number;
        const vertexCount = 2 * segments.length;
        /// OWN: released at the end of this function
        const vertices: _MergerVertexIndex[] = new Array<_MergerVertexIndex>(vertexCount);
        /// OWN: released at the end of this function
        const scratch: _MergerVertexIndex[] = new Array<_MergerVertexIndex>(vertexCount);
        /// OWN: released at the end of this function
        const candidates: number[] = new Array<number>(vertexCount);
        /// OWN: released at the end of this function
        const candidateScratch: number[] = new Array<number>(vertexCount);
        for (i = 0; i < vertexCount; ++i) {
            const p = i % 2 === 0 ? segments[i >> 1]!.getStart() : segments[i >> 1]!.getEnd();
            vertices[i] = new _MergerVertexIndex(p.getX(), p.getY(), i);
        }
        PolygonTopologicalMerger.sortMergerVertices(vertices, scratch, 0, vertexCount);
        for (i = 0; i < segments.length; ++i) {
            const seg = segments[i]!;
            const splitPoints: _SplitPoint[] = [];

            splitPoints.push(new _SplitPoint(0.0, seg.getStart()));
            splitPoints.push(new _SplitPoint(1.0, seg.getEnd()));
            const minX =
                (seg.getStart().getX() < seg.getEnd().getX() ? seg.getStart().getX() : seg.getEnd().getX()) - epsilon;
            const maxX =
                (seg.getStart().getX() > seg.getEnd().getX() ? seg.getStart().getX() : seg.getEnd().getX()) + epsilon;
            const minY =
                (seg.getStart().getY() < seg.getEnd().getY() ? seg.getStart().getY() : seg.getEnd().getY()) - epsilon;
            const maxY =
                (seg.getStart().getY() > seg.getEnd().getY() ? seg.getStart().getY() : seg.getEnd().getY()) + epsilon;
            let low = 0;
            let high = vertexCount;
            while (low < high) {
                const middle = low + ((high - low) >> 1);
                if (vertices[middle]!.getX() < minX) {
                    low = middle + 1;
                } else {
                    high = middle;
                }
            }
            let candidateCount = 0;
            for (j = low; j < vertexCount && vertices[j]!.getX() <= maxX; ++j) {
                if (vertices[j]!.getY() >= minY && vertices[j]!.getY() <= maxY) {
                    candidates[candidateCount++] = vertices[j]!.getOrder();
                }
            }
            // Keep the original order for equal split parameters and coordinates.
            PolygonTopologicalMerger.sortMergerOrders(candidates, candidateScratch, 0, candidateCount);
            for (j = 0; j < candidateCount; ++j) {
                const order = candidates[j]!;
                const source = segments[order >> 1]!;
                PolygonTopologicalMerger.maybeAddPointOnSegment(
                    seg,
                    order % 2 === 0 ? source.getStart() : source.getEnd(),
                    epsilon,
                    splitPoints,
                );
            }

            // Collections.sort is stable, as Array.prototype.sort.
            splitPoints.sort((a, b) => a.compareTo(b));
            const dedup = PolygonTopologicalMerger.dedupSplitPoints(splitPoints, epsilon);
            for (j = 0; j + 1 < dedup.length; ++j) {
                const p0 = dedup[j]!.getPoint();
                const p1 = dedup[j + 1]!.getPoint();
                if (PolygonTopologicalMerger.samePoint(p0, p1, epsilon)) {
                    continue;
                }
                const key = new _EdgeKey(p0, p1, epsilon);
                const delta = key.isForward(p0, epsilon) ? 1 : -1;
                const current = signedUsageRef.get(key);
                signedUsageRef.put(key, (current === undefined ? 0 : current) + delta);
            }
        }
    }

    /// BORROW: `valuesRef`, `scratchRef`: valid during the call
    private static sortMergerVertices(
        valuesRef: _MergerVertexIndex[],
        scratchRef: _MergerVertexIndex[],
        begin: number,
        end: number,
    ): void {
        if (end - begin < 2) {
            return;
        }
        const middle = begin + ((end - begin) >> 1);
        PolygonTopologicalMerger.sortMergerVertices(valuesRef, scratchRef, begin, middle);
        PolygonTopologicalMerger.sortMergerVertices(valuesRef, scratchRef, middle, end);
        let a = begin;
        let b = middle;
        for (let i = begin; i < end; ++i) {
            if (b === end || (a < middle && valuesRef[a]!.getX() <= valuesRef[b]!.getX())) {
                scratchRef[i] = valuesRef[a++]!;
            } else {
                scratchRef[i] = valuesRef[b++]!;
            }
        }
        for (let i = begin; i < end; ++i) {
            valuesRef[i] = scratchRef[i]!;
        }
    }

    /// BORROW: `valuesRef`, `scratchRef`: valid during the call
    private static sortMergerOrders(valuesRef: number[], scratchRef: number[], begin: number, end: number): void {
        if (end - begin < 2) {
            return;
        }
        const middle = begin + ((end - begin) >> 1);
        PolygonTopologicalMerger.sortMergerOrders(valuesRef, scratchRef, begin, middle);
        PolygonTopologicalMerger.sortMergerOrders(valuesRef, scratchRef, middle, end);
        let a = begin;
        let b = middle;
        for (let i = begin; i < end; ++i) {
            if (b === end || (a < middle && valuesRef[a]! <= valuesRef[b]!)) {
                scratchRef[i] = valuesRef[a++]!;
            } else {
                scratchRef[i] = valuesRef[b++]!;
            }
        }
        for (let i = begin; i < end; ++i) {
            valuesRef[i] = scratchRef[i]!;
        }
    }

    private static maybeAddPointOnSegment(seg: _Segment2D, p: Vertex2D, epsilon: number, out: _SplitPoint[]): void {
        const t = PolygonTopologicalMerger.parameterOnSegment(seg, p, epsilon);
        if (t < -0.5) {
            return;
        }
        out.push(new _SplitPoint(t, PolygonTopologicalMerger.copyVertex(p)));
    }

    private static parameterOnSegment(seg: _Segment2D, p: Vertex2D, epsilon: number): number {
        const dx = seg.getEnd().getX() - seg.getStart().getX();
        const dy = seg.getEnd().getY() - seg.getStart().getY();
        const len2 = dx * dx + dy * dy;
        let t: number;

        if (len2 <= epsilon * epsilon) {
            return -1.0;
        }
        t = ((p.getX() - seg.getStart().getX()) * dx + (p.getY() - seg.getStart().getY()) * dy) / len2;
        if (t < -epsilon || t > 1.0 + epsilon) {
            return -1.0;
        }
        if (t < 0.0) {
            t = 0.0;
        } else if (t > 1.0) {
            t = 1.0;
        }
        const projx = seg.getStart().getX() + t * dx;
        const projy = seg.getStart().getY() + t * dy;
        const dist2 = (p.getX() - projx) * (p.getX() - projx) + (p.getY() - projy) * (p.getY() - projy);
        if (dist2 > epsilon * epsilon) {
            return -1.0;
        }
        return t;
    }

    private static dedupSplitPoints(input: _SplitPoint[], epsilon: number): _SplitPoint[] {
        let i: number;
        const out: _SplitPoint[] = [];
        for (i = 0; i < input.length; ++i) {
            const cur = input[i]!;
            if (
                out.length === 0 ||
                Math.abs(out[out.length - 1]!.getSegmentParameter() - cur.getSegmentParameter()) > epsilon ||
                !PolygonTopologicalMerger.samePoint(out[out.length - 1]!.getPoint(), cur.getPoint(), epsilon)
            ) {
                out.push(cur);
            }
        }
        return out;
    }

    private static extractLoopsFromBoundaryEdges(edges: _DirectedEdge[], epsilon: number): Vertex2D[][] {
        let i: number;
        const outgoing = new HashMap<_PointKey, number[]>();
        const used = new Set<number>();
        const loops: Vertex2D[][] = [];

        for (i = 0; i < edges.length; ++i) {
            const key = new _PointKey(edges[i]!.getStart(), epsilon);
            if (!outgoing.containsKey(key)) {
                outgoing.put(key, []);
            }
            outgoing.get(key)!.push(i);
        }

        for (i = 0; i < edges.length; ++i) {
            if (used.has(i)) {
                continue;
            }
            const loop = PolygonTopologicalMerger.traceLoop(edges, i, outgoing, used, epsilon);
            if (loop.length >= 3) {
                loops.push(loop);
            }
        }
        return loops;
    }

    private static traceLoop(
        edges: _DirectedEdge[],
        startEdgeIndex: number,
        outgoing: HashMap<_PointKey, number[]>,
        used: Set<number>,
        epsilon: number,
    ): Vertex2D[] {
        const loop: Vertex2D[] = [];
        const startEdge = edges[startEdgeIndex]!;
        const start = startEdge.getStart();
        let current = startEdge.getEnd();
        let prevDx = startEdge.getEnd().getX() - startEdge.getStart().getX();
        let prevDy = startEdge.getEnd().getY() - startEdge.getStart().getY();
        let guard = edges.length * 2 + 4;
        let currentEdge: number;

        used.add(startEdgeIndex);
        loop.push(PolygonTopologicalMerger.copyVertex(start));
        loop.push(PolygonTopologicalMerger.copyVertex(current));

        while (!PolygonTopologicalMerger.samePoint(current, start, epsilon) && guard > 0) {
            const key = new _PointKey(current, epsilon);
            /// BORROW: element of `outgoing`; valid in this function
            const candidatesRef = outgoing.get(key);
            let nextEdge = -1;
            if (candidatesRef !== undefined) {
                nextEdge = PolygonTopologicalMerger.chooseNextEdge(edges, candidatesRef, used, prevDx, prevDy);
            }
            if (nextEdge < 0) {
                break;
            }
            used.add(nextEdge);
            currentEdge = nextEdge;
            const e = edges[currentEdge]!;
            prevDx = e.getEnd().getX() - e.getStart().getX();
            prevDy = e.getEnd().getY() - e.getStart().getY();
            current = e.getEnd();
            if (!PolygonTopologicalMerger.samePoint(current, start, epsilon)) {
                loop.push(PolygonTopologicalMerger.copyVertex(current));
            }
            guard--;
        }
        if (loop.length > 1 && PolygonTopologicalMerger.samePoint(loop[0]!, loop[loop.length - 1]!, epsilon)) {
            loop.splice(loop.length - 1, 1);
        }
        return loop;
    }

    private static chooseNextEdge(
        edges: _DirectedEdge[],
        candidates: number[],
        used: Set<number>,
        prevDx: number,
        prevDy: number,
    ): number {
        let i: number;
        let selected = -1;
        let bestAngle = Double.MAX_VALUE;

        for (i = 0; i < candidates.length; ++i) {
            const idx = candidates[i]!;
            if (used.has(idx)) {
                continue;
            }
            const e = edges[idx]!;
            const dx = e.getEnd().getX() - e.getStart().getX();
            const dy = e.getEnd().getY() - e.getStart().getY();
            const cross = prevDx * dy - prevDy * dx;
            const dot = prevDx * dx + prevDy * dy;
            let angle = Math.atan2(cross, dot);
            if (angle <= 0.0) {
                angle += JavaMath.PI * 2.0;
            }
            if (angle < bestAngle) {
                bestAngle = angle;
                selected = idx;
            }
        }
        return selected;
    }
}

class _Segment2D {
    public constructor(
        private readonly start: Vertex2D,
        private readonly end: Vertex2D,
    ) {}

    public getStart(): Vertex2D {
        return this.start;
    }

    public getEnd(): Vertex2D {
        return this.end;
    }
}

class _MergerVertexIndex {
    public constructor(
        private readonly x: number,
        private readonly y: number,
        private readonly order: number,
    ) {}

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    public getOrder(): number {
        return this.order;
    }
}

class _SplitPoint {
    public constructor(
        private readonly segmentParameter: number,
        private readonly point: Vertex2D,
    ) {}

    public getSegmentParameter(): number {
        return this.segmentParameter;
    }

    public getPoint(): Vertex2D {
        return this.point;
    }

    /// BORROW: `otherRef`: valid during the call
    public compareTo(otherRef: _SplitPoint): number {
        return Double.compare(this.segmentParameter, otherRef.segmentParameter);
    }
}

class _DirectedEdge {
    public constructor(
        private readonly start: Vertex2D,
        private readonly end: Vertex2D,
    ) {}

    public getStart(): Vertex2D {
        return this.start;
    }

    public getEnd(): Vertex2D {
        return this.end;
    }
}

/** `PolygonTopologicalMerger.copyVertex`, which Java's nested `EdgeKey` calls. */
function copyVertex(v: Vertex2D): Vertex2D {
    return new Vertex2D(v.getX(), v.getY(), v.getColor().r(), v.getColor().g(), v.getColor().b());
}

/** Java `Long.hashCode(long)`: `(int)(value ^ (value >>> 32))`. */
function longHashCode(value: number): number {
    const v = BigInt(value);
    return Number(BigInt.asIntN(32, v ^ (BigInt.asUintN(64, v) >> 32n)));
}

class _PointKey {
    private readonly quantizedX: number;
    private readonly quantizedY: number;

    public constructor(p: Vertex2D, epsilon: number) {
        this.quantizedX = JavaMath.round(p.getX() / epsilon);
        this.quantizedY = JavaMath.round(p.getY() / epsilon);
    }

    public getQuantizedX(): number {
        return this.quantizedX;
    }

    public getQuantizedY(): number {
        return this.quantizedY;
    }

    public hashCode(): number {
        let h = 17;
        h = (Math.imul(31, h) + longHashCode(this.quantizedX)) | 0;
        h = (Math.imul(31, h) + longHashCode(this.quantizedY)) | 0;
        return h;
    }

    public equals(obj: unknown): boolean {
        if (this === obj) {
            return true;
        }
        if (!(obj instanceof _PointKey)) {
            return false;
        }
        /// BORROW: parameter `obj`; valid in this function
        const otherRef = obj;
        return this.quantizedX === otherRef.quantizedX && this.quantizedY === otherRef.quantizedY;
    }
}

class _EdgeKey {
    private readonly start: Vertex2D;
    private readonly end: Vertex2D;
    private readonly startKey: _PointKey;
    private readonly endKey: _PointKey;

    public constructor(p0: Vertex2D, p1: Vertex2D, epsilon: number) {
        /// OWN: kept in attribute `startKey`, kept in attribute `endKey`
        const k0 = new _PointKey(p0, epsilon);
        /// OWN: kept in attribute `endKey`, kept in attribute `startKey`
        const k1 = new _PointKey(p1, epsilon);
        if (_EdgeKey.compareKeys(k0, k1) <= 0) {
            this.start = copyVertex(p0);
            this.end = copyVertex(p1);
            this.startKey = k0;
            this.endKey = k1;
        } else {
            this.start = copyVertex(p1);
            this.end = copyVertex(p0);
            this.startKey = k1;
            this.endKey = k0;
        }
    }

    public getStart(): Vertex2D {
        return this.start;
    }

    public getEnd(): Vertex2D {
        return this.end;
    }

    public isForward(candidate: Vertex2D, epsilon: number): boolean {
        return (
            Math.abs(this.start.getX() - candidate.getX()) <= epsilon &&
            Math.abs(this.start.getY() - candidate.getY()) <= epsilon
        );
    }

    public hashCode(): number {
        let h = 17;
        h = (Math.imul(31, h) + this.startKey.hashCode()) | 0;
        h = (Math.imul(31, h) + this.endKey.hashCode()) | 0;
        return h;
    }

    public equals(obj: unknown): boolean {
        if (this === obj) {
            return true;
        }
        if (!(obj instanceof _EdgeKey)) {
            return false;
        }
        /// BORROW: parameter `obj`; valid in this function
        const otherRef = obj;
        return this.startKey.equals(otherRef.startKey) && this.endKey.equals(otherRef.endKey);
    }

    private static compareKeys(a: _PointKey, b: _PointKey): number {
        if (a.getQuantizedX() < b.getQuantizedX()) {
            return -1;
        }
        if (a.getQuantizedX() > b.getQuantizedX()) {
            return 1;
        }
        if (a.getQuantizedY() < b.getQuantizedY()) {
            return -1;
        }
        if (a.getQuantizedY() > b.getQuantizedY()) {
            return 1;
        }
        return 0;
    }
}

/**
Java's `HashMap<EdgeKey, Integer> signedUsage`: lookups through the package
`HashMap` (`hashCode`/`equals` of `_EdgeKey`), and `entrySet` in the order a
JVM iterates the table, which decides the order of the boundary edges and so
the first vertex and the order of the merged contours.
*/
class _SignedUsageMap {
    /// OWN: part of this object; released with it
    private readonly map = new HashMap<_EdgeKey, number>();
    /// ARENA: keys of `map`, in insertion order; released with this map
    private readonly keys: _EdgeKey[] = [];
    /// OWN: part of this object; released with it
    private readonly order = new HashMapIterationOrder();

    /// BORROW: `keyRef`: valid during the call
    public get(keyRef: _EdgeKey): number | undefined {
        return this.map.get(keyRef);
    }

    /// ARENA: `keyRef`: kept in attribute `keys`
    public put(keyRef: _EdgeKey, value: number): void {
        if (!this.map.containsKey(keyRef)) {
            this.keys.push(keyRef);
            this.order.add(keyRef.hashCode());
        }
        this.map.put(keyRef, value);
    }

    public entrySet(): { key: _EdgeKey; value: number }[] {
        return this.order.order().map((index) => {
            /// ARENA: element of `keys`; valid in this function
            const keyRef = this.keys[index]!;
            return { key: keyRef, value: this.map.get(keyRef)! };
        });
    }
}
