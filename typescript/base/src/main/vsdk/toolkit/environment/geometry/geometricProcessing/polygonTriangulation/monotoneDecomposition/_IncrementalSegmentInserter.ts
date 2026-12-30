import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _Construct } from "./_Construct.js";
import { _TriangulationSegment } from "./_TriangulationSegment.js";
import { _TriangulationTrapezoid } from "./_TriangulationTrapezoid.js";
import { _TriangulationTrapezoidQueryNode } from "./_TriangulationTrapezoidQueryNode.js";

/** Incremental Seidel-map insertion. The traversal/relinking pass follows below. */
/**
Step 3.1.1 of [SEID1991].3: adds a segment to T(S) and Q(S).
*/
export class _IncrementalSegmentInserter {
    private constructor() {}
    /// ARENA (return): result of `_Construct.trapezoidAt`
    private static trap(index: number): _TriangulationTrapezoid {
        return _Construct.trapezoidAt(index);
    }

    private static normalizeSegmentForInsertion(segment: _TriangulationSegment, swapped: { value: boolean }): void {
        swapped.value = false;
        if (_Construct.greaterThan(segment.getEndPoint(), segment.getStartPoint())) {
            /// ARENA: `nodeRef`: result of `_TriangulationSegment.getStartPointQueryNode`; valid in this function
            const point = new Vector2Dd(segment.getStartPoint()),
                nodeRef = segment.getStartPointQueryNode();
            segment.getStartPoint().set(segment.getEndPoint());
            segment.getEndPoint().set(point);
            segment.setStartPointQueryNode(segment.getEndPointQueryNode());
            segment.setEndPointQueryNode(nodeRef);
            swapped.value = true;
        }
    }

    private static updateLowerNeighbourLinksAfterSplit(split: number, originalUpper: number): void {
        /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
        const trapezoidRef = this.trap(split);
        for (const lower of [trapezoidRef.getLowerLeftTrapezoidIndex(), trapezoidRef.getLowerRightTrapezoidIndex()]) {
            if (lower <= 0) continue;
            /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
            const neighbourRef = this.trap(lower);
            if (neighbourRef.getUpperLeftTrapezoidIndex() === originalUpper)
                neighbourRef.setUpperLeftTrapezoidIndex(split);
            if (neighbourRef.getUpperRightTrapezoidIndex() === originalUpper)
                neighbourRef.setUpperRightTrapezoidIndex(split);
        }
    }

    /**
    Splits the trapezoid that contains the endpoint by a horizontal line. Its sink
    becomes a Y node.
    */
    private static splitTrapezoidAtEndpoint(index: number, segment: _TriangulationSegment, first: boolean): number {
        const endpoint = first ? segment.getStartPoint() : segment.getEndPoint();
        const other = first ? segment.getEndPoint() : segment.getStartPoint();
        /// ARENA: result of `_TriangulationSegment.getStartPointQueryNode`, result of
        /// `_TriangulationSegment.getEndPointQueryNode`; valid in this function
        const rootRef = first ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode();
        const upper = rootRef!.locateEndpoint(endpoint, other),
            lower = _Construct.allocateTrapezoidIndex();
        if (lower < 0) return -1;
        /// OWN: `copy`: released at the end of this function
        /// ARENA: `oldRef`: result of `_IncrementalSegmentInserter.trap`; valid in this function
        const oldRef = this.trap(upper),
            copy = new _TriangulationTrapezoid();
        copy.copyFrom(oldRef);
        _Construct.setTrapezoidAt(lower, copy);
        oldRef.getLowerPoint().set(endpoint);
        copy.getUpperPoint().set(endpoint);
        oldRef.setLowerLeftTrapezoidIndex(lower);
        oldRef.setLowerRightTrapezoidIndex(0);
        copy.setUpperLeftTrapezoidIndex(upper);
        copy.setUpperRightTrapezoidIndex(0);
        this.updateLowerNeighbourLinksAfterSplit(lower, upper);
        /// ARENA: `upperSinkRef`, `lowerSinkRef`: result of `_Construct.allocateQueryNode`; valid in this function
        /// ARENA: `queryRef`: result of `_TriangulationTrapezoid.getSinkNode`; valid in this function
        const upperSinkRef = _Construct.allocateQueryNode(),
            lowerSinkRef = _Construct.allocateQueryNode(),
            queryRef = oldRef.getSinkNode();
        if (!upperSinkRef || !lowerSinkRef || !queryRef) return -1;
        queryRef.setQueryNodeType(_Construct.T_Y);
        queryRef.getSplitPoint().set(endpoint);
        queryRef.setSegmentIndex(index);
        queryRef.setLeftChild(lowerSinkRef);
        queryRef.setRightChild(upperSinkRef);
        upperSinkRef.setQueryNodeType(_Construct.T_SINK);
        upperSinkRef.setTrapezoidIndex(upper);
        upperSinkRef.setParent(queryRef);
        lowerSinkRef.setQueryNodeType(_Construct.T_SINK);
        lowerSinkRef.setTrapezoidIndex(lower);
        lowerSinkRef.setParent(queryRef);
        oldRef.setSinkNode(upperSinkRef);
        copy.setSinkNode(lowerSinkRef);
        return first ? lower : upper;
    }

    private static inserted(index: number, endpoint: number): boolean {
        /// BORROW: result of `_Construct.segmentAt`; valid in this function
        const segmentRef = _Construct.segmentAt(index);
        return _Construct
            .segmentAt(
                endpoint === _Construct.SEGMENT_FIRST_ENDPOINT
                    ? segmentRef.getPreviousSegmentIndex()
                    : segmentRef.getNextSegmentIndex(),
            )
            .isInserted();
    }

    private static locateOrInsertEndpointTrapezoid(
        index: number,
        segment: _TriangulationSegment,
        first: boolean,
        known: boolean,
        inserted: { value: boolean },
    ): number {
        inserted.value = false;
        if (known) {
            const endpoint = first ? segment.getStartPoint() : segment.getEndPoint();
            return (first ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode())!.locateEndpoint(
                endpoint,
                first ? segment.getEndPoint() : segment.getStartPoint(),
            );
        }
        inserted.value = true;
        return this.splitTrapezoidAtEndpoint(index, segment, first);
    }

    /**
    Merges the contiguous trapezoids of one side of the segment that have the same
    bounding segments.
    */
    private static mergeTrapezoids(segmentIndex: number, first: number, last: number, side: number): number {
        let current = first;
        while (
            current > 0 &&
            _Construct.greaterThanEqualTo(this.trap(current).getLowerPoint(), this.trap(last).getLowerPoint())
        ) {
            /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
            const cellRef = this.trap(current);
            const candidates = [cellRef.getLowerLeftTrapezoidIndex(), cellRef.getLowerRightTrapezoidIndex()];
            const next =
                candidates.find(
                    (value) =>
                        value > 0 &&
                        (side === _Construct.S_LEFT
                            ? this.trap(value).getRightSegmentIndex()
                            : this.trap(value).getLeftSegmentIndex()) === segmentIndex,
                ) ?? 0;
            if (next <= 0) break;
            /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
            const followingRef = this.trap(next);
            if (
                cellRef.getLeftSegmentIndex() !== followingRef.getLeftSegmentIndex() ||
                cellRef.getRightSegmentIndex() !== followingRef.getRightSegmentIndex()
            ) {
                current = next;
                continue;
            }
            /// ARENA: result of `_TriangulationTrapezoidQueryNode.getParent`; valid in this function
            const parentRef = followingRef.getSinkNode()!.getParent()!;
            if (parentRef.getLeftChild() === followingRef.getSinkNode()) parentRef.setLeftChild(cellRef.getSinkNode());
            else parentRef.setRightChild(cellRef.getSinkNode());
            for (const field of ["lowerLeftTrapezoidIndex", "lowerRightTrapezoidIndex"] as const) {
                cellRef[field] = followingRef[field];
                if (cellRef[field] <= 0) continue;
                /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
                const neighbourRef = this.trap(cellRef[field]);
                if (neighbourRef.getUpperLeftTrapezoidIndex() === next)
                    neighbourRef.setUpperLeftTrapezoidIndex(current);
                else if (neighbourRef.getUpperRightTrapezoidIndex() === next)
                    neighbourRef.setUpperRightTrapezoidIndex(current);
            }
            cellRef.getLowerPoint().set(followingRef.getLowerPoint());
            followingRef.setStatus(_Construct.ST_INVALID);
        }
        return 0;
    }

    /**
    Adds the endpoints that are not in T(S), threads the segment through the
    trapezoids from top to bottom, cutting each one in two (its sink becomes an X
    node), and merges the pieces of each side.
    */
    public static addSegment(segmentIndex: number): number {
        const s = new _TriangulationSegment();
        /// BORROW: result of `_TriangulationTrapezoid.getSinkNode`; valid in this function
        let skRef: _TriangulationTrapezoidQueryNode;
        let tfirstr = 0;
        let tlastr = 0;
        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this function
        let i1Ref: _TriangulationTrapezoidQueryNode;
        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this function
        let i2Ref: _TriangulationTrapezoidQueryNode;
        let t: number;
        let tn: number;
        let tribot = 0;
        const isSwapped = { value: false };
        let tmptriseg: number;

        /// BORROW: result of `_Construct.segmentAt`; valid in this function
        const srcRef = _Construct.segmentAt(segmentIndex);
        s.getStartPoint().set(srcRef.getStartPoint());
        s.getEndPoint().set(srcRef.getEndPoint());
        s.setInserted(srcRef.isInserted());
        s.setStartPointQueryNode(srcRef.getStartPointQueryNode());
        s.setEndPointQueryNode(srcRef.getEndPointQueryNode());
        s.setNextSegmentIndex(srcRef.getNextSegmentIndex());
        s.setPreviousSegmentIndex(srcRef.getPreviousSegmentIndex());
        this.normalizeSegmentForInsertion(s, isSwapped);

        const insertedFirstEndpoint = { value: false };
        const endpoint0AlreadyInserted = isSwapped.value
            ? this.inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT)
            : this.inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT);
        const tfirst = this.locateOrInsertEndpointTrapezoid(
            segmentIndex,
            s,
            true,
            endpoint0AlreadyInserted,
            insertedFirstEndpoint,
        );
        if (tfirst < 0) return -1;

        const insertedLastEndpoint = { value: false };
        const endpoint1AlreadyInserted = isSwapped.value
            ? this.inserted(segmentIndex, _Construct.SEGMENT_FIRST_ENDPOINT)
            : this.inserted(segmentIndex, _Construct.SEGMENT_LAST_ENDPOINT);
        const tlast = this.locateOrInsertEndpointTrapezoid(
            segmentIndex,
            s,
            false,
            endpoint1AlreadyInserted,
            insertedLastEndpoint,
        );
        if (tlast < 0) return -1;
        tribot = insertedLastEndpoint.value ? 0 : 1;

        t = tfirst;
        while (t > 0 && _Construct.greaterThanEqualTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint())) {
            const savedTrapezoidIndex = t;
            skRef = this.trap(t).getSinkNode()!;
            i1Ref = _Construct.allocateQueryNode()!;
            i2Ref = _Construct.allocateQueryNode()!;

            skRef.setQueryNodeType(_Construct.T_X);
            skRef.setSegmentIndex(segmentIndex);
            skRef.setLeftChild(i1Ref);
            skRef.setRightChild(i2Ref);

            i1Ref.setQueryNodeType(_Construct.T_SINK);
            i1Ref.setTrapezoidIndex(t);
            i1Ref.setParent(skRef);

            i2Ref.setQueryNodeType(_Construct.T_SINK);
            tn = _Construct.allocateTrapezoidIndex();
            if (tn < 0) return -1;
            _Construct.setTrapezoidAt(tn, new _TriangulationTrapezoid());
            i2Ref.setTrapezoidIndex(tn);
            this.trap(tn).setStatus(_Construct.ST_VALID);
            i2Ref.setParent(skRef);

            if (t === tfirst) tfirstr = tn;
            if (_Construct.equalTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint())) tlastr = tn;

            this.trap(tn).copyFrom(this.trap(t));
            this.trap(t).setSinkNode(i1Ref);
            this.trap(tn).setSinkNode(i2Ref);
            const savedNewTrapezoidIndex = tn;

            if (this.trap(t).getLowerLeftTrapezoidIndex() <= 0 && this.trap(t).getLowerRightTrapezoidIndex() <= 0) {
                break;
            } else if (
                this.trap(t).getLowerLeftTrapezoidIndex() > 0 &&
                this.trap(t).getLowerRightTrapezoidIndex() <= 0
            ) {
                if (this.trap(t).getUpperLeftTrapezoidIndex() > 0 && this.trap(t).getUpperRightTrapezoidIndex() > 0) {
                    if (this.trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (this.trap(t).getSavedUpperNeighborSide() === _Construct.S_LEFT) {
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            this.trap(this.trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(this.trap(t).getUpperLeftTrapezoidIndex());
                            this.trap(t).setUpperLeftTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        this.trap(t).setSavedUpperNeighborIndex(0);
                        this.trap(tn).setSavedUpperNeighborIndex(0);
                    } else {
                        this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                        this.trap(t).setUpperRightTrapezoidIndex(-1);
                        this.trap(tn).setUpperRightTrapezoidIndex(-1);
                        this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                } else {
                    const tmpUpperIndex = this.trap(t).getUpperLeftTrapezoidIndex();
                    const td0 = this.trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    const td1 = this.trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if (
                            this.trap(td0).getRightSegmentIndex() > 0 &&
                            !_Construct.isLeftOfSegment(this.trap(td0).getRightSegmentIndex(), s.getEndPoint())
                        ) {
                            this.trap(t).setUpperLeftTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperLeftTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    } else {
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (
                    _Construct.equalTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint()) &&
                    tribot !== 0
                ) {
                    tmptriseg = isSwapped.value
                        ? _Construct.segmentAt(segmentIndex).getPreviousSegmentIndex()
                        : _Construct.segmentAt(segmentIndex).getNextSegmentIndex();
                    if (tmptriseg > 0 && _Construct.isLeftOfSegment(tmptriseg, s.getStartPoint())) {
                        this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        this.trap(tn).setLowerLeftTrapezoidIndex(-1);
                        this.trap(tn).setLowerRightTrapezoidIndex(-1);
                    } else {
                        this.trap(this.trap(tn).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                        this.trap(t).setLowerLeftTrapezoidIndex(-1);
                        this.trap(t).setLowerRightTrapezoidIndex(-1);
                    }
                } else {
                    /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
                    const lowerRef = this.trap(this.trap(t).getLowerLeftTrapezoidIndex());
                    if (lowerRef.getUpperLeftTrapezoidIndex() > 0 && lowerRef.getUpperRightTrapezoidIndex() > 0) {
                        if (lowerRef.getUpperLeftTrapezoidIndex() === t) {
                            lowerRef.setSavedUpperNeighborIndex(lowerRef.getUpperRightTrapezoidIndex());
                            lowerRef.setSavedUpperNeighborSide(_Construct.S_LEFT);
                        } else {
                            lowerRef.setSavedUpperNeighborIndex(lowerRef.getUpperLeftTrapezoidIndex());
                            lowerRef.setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    lowerRef.setUpperLeftTrapezoidIndex(t);
                    lowerRef.setUpperRightTrapezoidIndex(tn);
                }
                t = this.trap(t).getLowerLeftTrapezoidIndex();
            } else if (
                this.trap(t).getLowerLeftTrapezoidIndex() <= 0 &&
                this.trap(t).getLowerRightTrapezoidIndex() > 0
            ) {
                if (this.trap(t).getUpperLeftTrapezoidIndex() > 0 && this.trap(t).getUpperRightTrapezoidIndex() > 0) {
                    if (this.trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (this.trap(t).getSavedUpperNeighborSide() === _Construct.S_LEFT) {
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            this.trap(this.trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(this.trap(t).getUpperLeftTrapezoidIndex());
                            this.trap(t).setUpperLeftTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        this.trap(t).setSavedUpperNeighborIndex(0);
                        this.trap(tn).setSavedUpperNeighborIndex(0);
                    } else {
                        this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                        this.trap(t).setUpperRightTrapezoidIndex(-1);
                        this.trap(tn).setUpperRightTrapezoidIndex(-1);
                        this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                } else {
                    const tmpUpperIndex = this.trap(t).getUpperLeftTrapezoidIndex();
                    const td0 = this.trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    const td1 = this.trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if (
                            this.trap(td0).getRightSegmentIndex() > 0 &&
                            !_Construct.isLeftOfSegment(this.trap(td0).getRightSegmentIndex(), s.getEndPoint())
                        ) {
                            this.trap(t).setUpperLeftTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperLeftTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    } else {
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (
                    _Construct.equalTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint()) &&
                    tribot !== 0
                ) {
                    tmptriseg = isSwapped.value
                        ? _Construct.segmentAt(segmentIndex).getPreviousSegmentIndex()
                        : _Construct.segmentAt(segmentIndex).getNextSegmentIndex();
                    if (tmptriseg > 0 && _Construct.isLeftOfSegment(tmptriseg, s.getStartPoint())) {
                        this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                        this.trap(tn).setLowerLeftTrapezoidIndex(-1);
                        this.trap(tn).setLowerRightTrapezoidIndex(-1);
                    } else {
                        this.trap(this.trap(tn).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                        this.trap(t).setLowerLeftTrapezoidIndex(-1);
                        this.trap(t).setLowerRightTrapezoidIndex(-1);
                    }
                } else {
                    /// ARENA: result of `_IncrementalSegmentInserter.trap`; valid in this function
                    const lowerRef = this.trap(this.trap(t).getLowerRightTrapezoidIndex());
                    if (lowerRef.getUpperLeftTrapezoidIndex() > 0 && lowerRef.getUpperRightTrapezoidIndex() > 0) {
                        if (lowerRef.getUpperLeftTrapezoidIndex() === t) {
                            lowerRef.setSavedUpperNeighborIndex(lowerRef.getUpperRightTrapezoidIndex());
                            lowerRef.setSavedUpperNeighborSide(_Construct.S_LEFT);
                        } else {
                            lowerRef.setSavedUpperNeighborIndex(lowerRef.getUpperLeftTrapezoidIndex());
                            lowerRef.setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    lowerRef.setUpperLeftTrapezoidIndex(t);
                    lowerRef.setUpperRightTrapezoidIndex(tn);
                }
                t = this.trap(t).getLowerRightTrapezoidIndex();
            } else {
                let tnext: number;
                // The two lower neighbours meet at the lower point
                const isD0 = !_Construct.isLeftOf(s.getStartPoint(), s.getEndPoint(), this.trap(t).getLowerPoint());

                if (this.trap(t).getUpperLeftTrapezoidIndex() > 0 && this.trap(t).getUpperRightTrapezoidIndex() > 0) {
                    if (this.trap(t).getSavedUpperNeighborIndex() > 0) {
                        if (this.trap(t).getSavedUpperNeighborSide() === _Construct.S_LEFT) {
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                            this.trap(this.trap(tn).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                            this.trap(t).setUpperRightTrapezoidIndex(this.trap(t).getUpperLeftTrapezoidIndex());
                            this.trap(t).setUpperLeftTrapezoidIndex(this.trap(t).getSavedUpperNeighborIndex());
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(t).getUpperRightTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                        }
                        this.trap(t).setSavedUpperNeighborIndex(0);
                        this.trap(tn).setSavedUpperNeighborIndex(0);
                    } else {
                        this.trap(tn).setUpperLeftTrapezoidIndex(this.trap(t).getUpperRightTrapezoidIndex());
                        this.trap(tn).setUpperRightTrapezoidIndex(-1);
                        this.trap(t).setUpperRightTrapezoidIndex(-1);
                        this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(tn);
                    }
                } else {
                    const tmpUpperIndex = this.trap(t).getUpperLeftTrapezoidIndex();
                    const td0 = this.trap(tmpUpperIndex).getLowerLeftTrapezoidIndex();
                    const td1 = this.trap(tmpUpperIndex).getLowerRightTrapezoidIndex();
                    if (td0 > 0 && td1 > 0) {
                        if (
                            this.trap(td0).getRightSegmentIndex() > 0 &&
                            !_Construct.isLeftOfSegment(this.trap(td0).getRightSegmentIndex(), s.getEndPoint())
                        ) {
                            this.trap(t).setUpperLeftTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(tn).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                        } else {
                            this.trap(tn).setUpperLeftTrapezoidIndex(-1);
                            this.trap(tn).setUpperRightTrapezoidIndex(-1);
                            this.trap(t).setUpperRightTrapezoidIndex(-1);
                            this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        }
                    } else {
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerLeftTrapezoidIndex(t);
                        this.trap(this.trap(t).getUpperLeftTrapezoidIndex()).setLowerRightTrapezoidIndex(tn);
                    }
                }

                if (
                    _Construct.equalTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint()) &&
                    tribot !== 0
                ) {
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(tn);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    this.trap(tn).setLowerLeftTrapezoidIndex(this.trap(t).getLowerRightTrapezoidIndex());
                    this.trap(t).setLowerRightTrapezoidIndex(-1);
                    this.trap(tn).setLowerRightTrapezoidIndex(-1);
                    tnext = this.trap(t).getLowerRightTrapezoidIndex();
                } else if (isD0) {
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(tn);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    this.trap(t).setLowerRightTrapezoidIndex(-1);
                    tnext = this.trap(t).getLowerLeftTrapezoidIndex();
                } else {
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    this.trap(this.trap(t).getLowerLeftTrapezoidIndex()).setUpperRightTrapezoidIndex(-1);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperLeftTrapezoidIndex(t);
                    this.trap(this.trap(t).getLowerRightTrapezoidIndex()).setUpperRightTrapezoidIndex(tn);
                    this.trap(tn).setLowerLeftTrapezoidIndex(this.trap(t).getLowerRightTrapezoidIndex());
                    this.trap(tn).setLowerRightTrapezoidIndex(-1);
                    tnext = this.trap(t).getLowerRightTrapezoidIndex();
                }
                t = tnext;
            }
            this.trap(savedTrapezoidIndex).setRightSegmentIndex(segmentIndex);
            this.trap(savedNewTrapezoidIndex).setLeftSegmentIndex(segmentIndex);
        }

        this.mergeTrapezoids(segmentIndex, tfirst, tlast, _Construct.S_LEFT);
        this.mergeTrapezoids(segmentIndex, tfirstr, tlastr, _Construct.S_RIGHT);
        _Construct.segmentAt(segmentIndex).setInserted(true);
        return 0;
    }
}
