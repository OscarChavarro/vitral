import { VSDKFatalException } from "../../../../../common/VSDKFatalException.js";
import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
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
    private static nextQueryNodeIndex = 1;
    private static nextTrapezoidIndex = 1;
    /// OWN: elements are part of this object until `_Construct.resetTrapezoidQueryNodes`
    private static queryNodes: Array<_TriangulationTrapezoidQueryNode | null> = [];
    /// OWN: elements are part of this object until `_Construct.resetTrapezoids`
    private static trapezoids: Array<_TriangulationTrapezoid | null> = [];
    private static segments: _TriangulationSegment[] = [];
    private constructor() {}

    /// BORROW (return): static table; its elements are held until `_Construct.resetTrapezoids`
    public static getTrapezoids(): Array<_TriangulationTrapezoid | null> {
        return _Construct.trapezoids;
    }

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
        /// BORROW: result of `_Construct.segmentAt`; valid in this function
        const sRef = this.segmentAt(segmentIndex);
        return this.isLeftOf(sRef.getStartPoint(), sRef.getEndPoint(), point);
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
    /// ARENA (return): trapezoid of `_Construct.trapezoids`; held until `_Construct.resetTrapezoids`
    public static trapezoidAt(index: number): _TriangulationTrapezoid {
        /// BORROW: element of `trapezoids`; valid in this function
        const trapezoidRef = index > 0 ? this.trapezoids[index] : null;
        if (!trapezoidRef) throw new VSDKFatalException(this.INVALID_CONTOURS);
        return trapezoidRef;
    }
    /// OWN: `value`: ownership passes to `trapezoids`; held until `_Construct.resetTrapezoids`
    public static setTrapezoidAt(index: number, value: _TriangulationTrapezoid): void {
        this.trapezoids[index] = value;
    }
    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public static allocateQueryNode(): _TriangulationTrapezoidQueryNode | null {
        if (this.nextQueryNodeIndex >= this.queryNodes.length) return null;
        /// OWN: kept in `queryNodes`, returned to the caller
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
    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private static initQueryStructure(segmentIndex: number): _TriangulationTrapezoidQueryNode | null {
        /// BORROW: result of `_Construct.segmentAt`; valid in this function
        const segmentRef = this.segmentAt(segmentIndex);
        this.resetTrapezoids();
        this.resetTrapezoidQueryNodes();
        /// ARENA: `upperRef`, `outsideUpperRef`, `lowerRef`: result of `_Construct.allocateQueryNode`; valid in this
        /// function
        const upperRef = this.allocateQueryNode(),
            outsideUpperRef = this.allocateQueryNode(),
            lowerRef = this.allocateQueryNode();
        /// ARENA: `outsideLowerRef`, `splitRef`, `leftRef`, `rightRef`: result of `_Construct.allocateQueryNode`; valid
        /// in this function
        const outsideLowerRef = this.allocateQueryNode(),
            splitRef = this.allocateQueryNode(),
            leftRef = this.allocateQueryNode(),
            rightRef = this.allocateQueryNode();
        if (!upperRef || !outsideUpperRef || !lowerRef || !outsideLowerRef || !splitRef || !leftRef || !rightRef)
            return null;
        const isUpward = this.greaterThan(segmentRef.getEndPoint(), segmentRef.getStartPoint());
        upperRef.setQueryNodeType(this.T_Y);
        upperRef.getSplitPoint().set(isUpward ? segmentRef.getEndPoint() : segmentRef.getStartPoint());
        upperRef.setRightChild(outsideUpperRef);
        outsideUpperRef.setQueryNodeType(this.T_SINK);
        outsideUpperRef.setParent(upperRef);
        upperRef.setLeftChild(lowerRef);
        lowerRef.setQueryNodeType(this.T_Y);
        lowerRef.setParent(upperRef);
        lowerRef.getSplitPoint().set(isUpward ? segmentRef.getStartPoint() : segmentRef.getEndPoint());
        lowerRef.setLeftChild(outsideLowerRef);
        outsideLowerRef.setQueryNodeType(this.T_SINK);
        outsideLowerRef.setParent(lowerRef);
        lowerRef.setRightChild(splitRef);
        splitRef.setQueryNodeType(this.T_X);
        splitRef.setSegmentIndex(segmentIndex);
        splitRef.setParent(lowerRef);
        splitRef.setLeftChild(leftRef);
        leftRef.setQueryNodeType(this.T_SINK);
        leftRef.setParent(splitRef);
        splitRef.setRightChild(rightRef);
        rightRef.setQueryNodeType(this.T_SINK);
        rightRef.setParent(splitRef);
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
        t1.getUpperPoint().set(upperRef.getSplitPoint());
        t2.getUpperPoint().set(upperRef.getSplitPoint());
        t4.getLowerPoint().set(upperRef.getSplitPoint());
        t1.getLowerPoint().set(lowerRef.getSplitPoint());
        t2.getLowerPoint().set(lowerRef.getSplitPoint());
        t3.getUpperPoint().set(lowerRef.getSplitPoint());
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
        t1.setSinkNode(leftRef);
        t2.setSinkNode(rightRef);
        t3.setSinkNode(outsideLowerRef);
        t4.setSinkNode(outsideUpperRef);
        outsideUpperRef.setTrapezoidIndex(top);
        outsideLowerRef.setTrapezoidIndex(bottom);
        leftRef.setTrapezoidIndex(first);
        rightRef.setTrapezoidIndex(second);
        segmentRef.setInserted(true);
        return upperRef;
    }

    /**
    @returns trapezoid that contains the end of the segment, next to the segment.
    As the segment does not cross the ones of S, it only leaves each trapezoid
    through its lower side, or through its upper one if the segment goes up.
    */
    /// BORROW: `sRef`: valid during the call
    private static traceSegment(sRef: _TriangulationSegment, trapezoidIndex: number): number {
        const isUpward = this.greaterThan(sRef.getEndPoint(), sRef.getStartPoint());
        let current = trapezoidIndex;

        for (let steps = 0; steps < this.trapezoids.length; steps++) {
            /// BORROW: result of `_Construct.trapezoidAt`; valid in this function
            const tRef = this.trapezoidAt(current);
            const side = isUpward ? tRef.getUpperPoint() : tRef.getLowerPoint();
            if (!(isUpward ? this.greaterThan(sRef.getEndPoint(), side) : this.greaterThan(side, sRef.getEndPoint()))) {
                return current;
            }
            const left = isUpward ? tRef.getUpperLeftTrapezoidIndex() : tRef.getLowerLeftTrapezoidIndex();
            const right = isUpward ? tRef.getUpperRightTrapezoidIndex() : tRef.getLowerRightTrapezoidIndex();
            if (left > 0 && right > 0) {
                // The two neighbours meet at the vertex of this side
                current = this.isLeftOf(sRef.getStartPoint(), sRef.getEndPoint(), side) ? right : left;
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
                /// BORROW: result of `_Construct.segmentAt`; valid in this function
                const sRef = this.segmentAt(i);
                if (sRef.isInserted()) {
                    current = 0;
                    continue;
                }
                if (current === 0) {
                    current = sRef.getStartPointQueryNode()!.locateEndpoint(sRef.getStartPoint(), sRef.getEndPoint());
                }
                sRef.setStartPointQueryNode(this.trapezoidAt(current).getSinkNode());
                current = this.traceSegment(sRef, current);
                sRef.setEndPointQueryNode(this.trapezoidAt(current).getSinkNode());
            }
        }
    }

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    public static constructTrapezoids(nseg: number): number {
        this.prepareStorage(nseg);
        /// BORROW: result of `_Construct.initQueryStructure`; valid in this function
        const rootRef = this.initQueryStructure(_RandomSegmentOrder.chooseSegment());

        for (let i = 1; i <= nseg; i++) {
            this.segments[i]!.setStartPointQueryNode(rootRef);
            this.segments[i]!.setEndPointQueryNode(rootRef);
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
