import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import { _PlanarPredicates } from "../basicTriangulationRoutines/planar/_PlanarPredicates.js";
import { _TriangulationSegment } from "./_TriangulationSegment.js";
import { _TriangulationTrapezoid } from "./_TriangulationTrapezoid.js";
import { _TriangulationTrapezoidQueryNode } from "./_TriangulationTrapezoidQueryNode.js";
import { _IncrementalSegmentInserter } from "./_IncrementalSegmentInserter.js";
import { _InsertionBatchSchedule } from "./_InsertionBatchSchedule.js";
import { _RandomSegmentOrder } from "./_RandomSegmentOrder.js";

/**
Trapezoidation T(S) of a set of segments and its query structure Q(S), built as
in the algorithm of [SEID1991].3.
*/
export class _Construct {
    public static readonly INVALID_CONTOURS = "The polygon has contours that cross, overlap or touch";
    public static readonly T_X = 1;
    public static readonly T_Y = 2;
    public static readonly T_SINK = 3;
    public static readonly SEGMENT_FIRST_ENDPOINT = 1;
    public static readonly SEGMENT_LAST_ENDPOINT = 2;
    public static readonly TRIANGULATION_INFINITY = 1 << 30;
    public static readonly S_LEFT = 1;
    public static readonly S_RIGHT = 2;
    public static readonly ST_VALID = 1;
    public static readonly ST_INVALID = 2;
    public static nextQueryNodeIndex = 1;
    public static nextTrapezoidIndex = 1;
    public static queryNodes: Array<_TriangulationTrapezoidQueryNode | null> = [];
    public static trapezoids: Array<_TriangulationTrapezoid | null> = [];
    public static segments: _TriangulationSegment[] = [];
    private constructor() {}

    public static resetTrapezoidQueryNodes(): void {
        this.queryNodes.fill(null);
        this.nextQueryNodeIndex = 1;
    }
    public static resetTrapezoids(): void {
        this.trapezoids.fill(null);
        this.nextTrapezoidIndex = 1;
    }
    public static prepareStorage(count: number): void {
        const segmentCapacity = count + 1;
        const trapezoidCapacity = 16 * count + 16;
        const queryCapacity = 32 * count + 32;
        if (this.segments.length !== segmentCapacity)
            this.segments = Array.from({ length: segmentCapacity }, () => new _TriangulationSegment());
        if (this.trapezoids.length !== trapezoidCapacity)
            this.trapezoids = Array.from({ length: trapezoidCapacity }, () => null);
        else this.trapezoids.fill(null);
        if (this.queryNodes.length !== queryCapacity)
            this.queryNodes = Array.from({ length: queryCapacity }, () => null);
        else this.queryNodes.fill(null);
        this.nextQueryNodeIndex = 1;
        this.nextTrapezoidIndex = 1;
    }
    /**
    Order of the points of [SEID1991].2: by y, and from left to right for the same
    y. It is exact, so two different points never have the same height.
    */
    public static greaterThan(a: Vector2Dd, b: Vector2Dd): boolean {
        return a.y() > b.y() || (a.y() === b.y() && a.x() > b.x());
    }
    public static lessThan(a: Vector2Dd, b: Vector2Dd): boolean {
        return this.greaterThan(b, a);
    }
    public static greaterThanEqualTo(a: Vector2Dd, b: Vector2Dd): boolean {
        return !this.greaterThan(b, a);
    }
    public static equalTo(a: Vector2Dd, b: Vector2Dd): boolean {
        return a.x() === b.x() && a.y() === b.y();
    }
    /**
    Decision of the X nodes of [SEID1991].3.
    */
    public static isLeftOfSegment(segmentIndex: number, point: Vector2Dd): boolean {
        const s = this.segmentAt(segmentIndex);
        return this.isLeftOf(s.getStartPoint(), s.getEndPoint(), point);
    }
    /**
    @returns true if the point is at the left of the line by the first two points,
    in any order, seen with the up direction up
    */
    public static isLeftOf(a: Vector2Dd, b: Vector2Dd, point: Vector2Dd): boolean {
        return this.greaterThan(b, a)
            ? _PlanarPredicates.orientation(a, b, point) > 0
            : _PlanarPredicates.orientation(b, a, point) > 0;
    }
    public static segmentAt(index: number): _TriangulationSegment {
        return this.segments[index]!;
    }
    public static setSegmentInserted(index: number, value: boolean): void {
        this.segmentAt(index).setInserted(value);
    }
    /**
    A trapezoid is only missing when the contours are not valid.
    */
    public static trapezoidAt(index: number): _TriangulationTrapezoid {
        const trapezoid = index > 0 ? this.trapezoids[index] : null;
        if (!trapezoid) throw new VSDKFatalException(this.INVALID_CONTOURS);
        return trapezoid;
    }
    public static setTrapezoidAt(index: number, value: _TriangulationTrapezoid): void {
        this.trapezoids[index] = value;
    }
    public static allocateQueryNode(): _TriangulationTrapezoidQueryNode | null {
        if (this.nextQueryNodeIndex >= this.queryNodes.length) return null;
        const node = new _TriangulationTrapezoidQueryNode();
        this.queryNodes[this.nextQueryNodeIndex++] = node;
        return node;
    }
    public static allocateTrapezoidIndex(): number {
        return this.nextTrapezoidIndex >= this.trapezoids.length ? -1 : this.nextTrapezoidIndex++;
    }

    /**
    Step 2 of [SEID1991].3: T(S) and Q(S) for only one segment.
    */
    private static initQueryStructure(segmentIndex: number): _TriangulationTrapezoidQueryNode | null {
        const segment = this.segmentAt(segmentIndex);
        this.resetTrapezoids();
        this.resetTrapezoidQueryNodes();
        const upper = this.allocateQueryNode(),
            outsideUpper = this.allocateQueryNode(),
            lower = this.allocateQueryNode();
        const outsideLower = this.allocateQueryNode(),
            split = this.allocateQueryNode(),
            left = this.allocateQueryNode(),
            right = this.allocateQueryNode();
        if (!upper || !outsideUpper || !lower || !outsideLower || !split || !left || !right) return null;
        const isUpward = this.greaterThan(segment.getEndPoint(), segment.getStartPoint());
        upper.setQueryNodeType(this.T_Y);
        upper.getSplitPoint().set(isUpward ? segment.getEndPoint() : segment.getStartPoint());
        upper.setRightChild(outsideUpper);
        outsideUpper.setQueryNodeType(this.T_SINK);
        outsideUpper.setParent(upper);
        upper.setLeftChild(lower);
        lower.setQueryNodeType(this.T_Y);
        lower.setParent(upper);
        lower.getSplitPoint().set(isUpward ? segment.getStartPoint() : segment.getEndPoint());
        lower.setLeftChild(outsideLower);
        outsideLower.setQueryNodeType(this.T_SINK);
        outsideLower.setParent(lower);
        lower.setRightChild(split);
        split.setQueryNodeType(this.T_X);
        split.setSegmentIndex(segmentIndex);
        split.setParent(lower);
        split.setLeftChild(left);
        left.setQueryNodeType(this.T_SINK);
        left.setParent(split);
        split.setRightChild(right);
        right.setQueryNodeType(this.T_SINK);
        right.setParent(split);
        const first = this.allocateTrapezoidIndex(),
            second = this.allocateTrapezoidIndex(),
            bottom = this.allocateTrapezoidIndex(),
            top = this.allocateTrapezoidIndex();
        if (first < 0 || second < 0 || bottom < 0 || top < 0) return null;
        for (const index of [first, second, bottom, top]) this.trapezoids[index] = new _TriangulationTrapezoid();
        const t1 = this.trapezoidAt(first),
            t2 = this.trapezoidAt(second),
            t3 = this.trapezoidAt(bottom),
            t4 = this.trapezoidAt(top);
        t1.getUpperPoint().set(upper.getSplitPoint());
        t2.getUpperPoint().set(upper.getSplitPoint());
        t4.getLowerPoint().set(upper.getSplitPoint());
        t1.getLowerPoint().set(lower.getSplitPoint());
        t2.getLowerPoint().set(lower.getSplitPoint());
        t3.getUpperPoint().set(lower.getSplitPoint());
        t4.getUpperPoint().set(this.TRIANGULATION_INFINITY, this.TRIANGULATION_INFINITY);
        t3.getLowerPoint().set(-this.TRIANGULATION_INFINITY, -this.TRIANGULATION_INFINITY);
        t1.setRightSegmentIndex(segmentIndex);
        t2.setLeftSegmentIndex(segmentIndex);
        t1.setUpperLeftTrapezoidIndex(top);
        t2.setUpperLeftTrapezoidIndex(top);
        t1.setLowerLeftTrapezoidIndex(bottom);
        t2.setLowerLeftTrapezoidIndex(bottom);
        t4.setLowerLeftTrapezoidIndex(first);
        t3.setUpperLeftTrapezoidIndex(first);
        t4.setLowerRightTrapezoidIndex(second);
        t3.setUpperRightTrapezoidIndex(second);
        t1.setSinkNode(left);
        t2.setSinkNode(right);
        t3.setSinkNode(outsideLower);
        t4.setSinkNode(outsideUpper);
        outsideUpper.setTrapezoidIndex(top);
        outsideLower.setTrapezoidIndex(bottom);
        left.setTrapezoidIndex(first);
        right.setTrapezoidIndex(second);
        segment.setInserted(true);
        return upper;
    }

    /**
    @returns trapezoid that contains the end of the segment, next to the segment.
    As the segment does not cross the ones of S, it only leaves each trapezoid
    through its lower side, or through its upper one if the segment goes up.
    */
    private static traceSegment(s: _TriangulationSegment, trapezoidIndex: number): number {
        const isUpward = this.greaterThan(s.getEndPoint(), s.getStartPoint());
        let current = trapezoidIndex;

        for (let steps = 0; steps < this.trapezoids.length; steps++) {
            const t = this.trapezoidAt(current);
            const side = isUpward ? t.getUpperPoint() : t.getLowerPoint();
            if (!(isUpward ? this.greaterThan(s.getEndPoint(), side) : this.greaterThan(side, s.getEndPoint()))) {
                return current;
            }
            const left = isUpward ? t.getUpperLeftTrapezoidIndex() : t.getLowerLeftTrapezoidIndex();
            const right = isUpward ? t.getUpperRightTrapezoidIndex() : t.getLowerRightTrapezoidIndex();
            if (left > 0 && right > 0) {
                // The two neighbours meet at the vertex of this side
                current = this.isLeftOf(s.getStartPoint(), s.getEndPoint(), side) ? right : left;
            } else {
                current = left > 0 ? left : right;
            }
        }
        throw new VSDKFatalException(this.INVALID_CONTOURS);
    }

    /**
    Step 3.2 of [SEID1991].3: traces the contours through T(S), to find the
    trapezoids of the endpoints of the segments that are not inserted yet. The
    query structure is only used where a trace starts: at a vertex of T(S), from
    the trapezoid that the previous trace found for it, or at the first vertex of
    a contour, as in the theorem 3.
    */
    private static traceContours(nseg: number): void {
        let last: number;
        for (let first = 1; first <= nseg; first = last + 1) {
            last = this.segmentAt(first).getPreviousSegmentIndex();
            let current = 0;
            for (let i = first; i <= last; i++) {
                const s = this.segmentAt(i);
                if (s.isInserted()) {
                    current = 0;
                    continue;
                }
                if (current === 0) {
                    current = s.getStartPointQueryNode()!.locateEndpoint(s.getStartPoint(), s.getEndPoint());
                }
                s.setStartPointQueryNode(this.trapezoidAt(current).getSinkNode());
                current = this.traceSegment(s, current);
                s.setEndPointQueryNode(this.trapezoidAt(current).getSinkNode());
            }
        }
    }

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    public static constructTrapezoids(nseg: number): number {
        this.prepareStorage(nseg);
        const root = this.initQueryStructure(_RandomSegmentOrder.chooseSegment());

        for (let i = 1; i <= nseg; i++) {
            this.segments[i]!.setStartPointQueryNode(root);
            this.segments[i]!.setEndPointQueryNode(root);
        }

        // Step 3
        const logStar = _InsertionBatchSchedule.mathLogStarN(nseg);
        for (let h = 1; h <= logStar; h++) {
            // Step 3.1
            for (
                let i = _InsertionBatchSchedule.mathN(nseg, h - 1) + 1;
                i <= _InsertionBatchSchedule.mathN(nseg, h);
                i++
            ) {
                _IncrementalSegmentInserter.addSegment(_RandomSegmentOrder.chooseSegment());
            }
            this.traceContours(nseg);
        }

        // Step 4
        for (let i = _InsertionBatchSchedule.mathN(nseg, logStar) + 1; i <= nseg; i++) {
            _IncrementalSegmentInserter.addSegment(_RandomSegmentOrder.chooseSegment());
        }
        return 0;
    }
}
