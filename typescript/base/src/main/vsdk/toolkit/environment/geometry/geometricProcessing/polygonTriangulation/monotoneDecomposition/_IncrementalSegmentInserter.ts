import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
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
    private static trap(index: number): _TriangulationTrapezoid {
        return _Construct.trapezoidAt(index);
    }

    private static normalizeSegmentForInsertion(segment: _TriangulationSegment, swapped: { value: boolean }): void {
        swapped.value = false;
        if (_Construct.greaterThan(segment.getEndPoint(), segment.getStartPoint())) {
            const point = new Vector2Dd(segment.getStartPoint()),
                node = segment.getStartPointQueryNode();
            segment.getStartPoint().set(segment.getEndPoint());
            segment.getEndPoint().set(point);
            segment.setStartPointQueryNode(segment.getEndPointQueryNode());
            segment.setEndPointQueryNode(node);
            swapped.value = true;
        }
    }

    private static updateLowerNeighbourLinksAfterSplit(split: number, originalUpper: number): void {
        const trapezoid = this.trap(split);
        for (const lower of [trapezoid.getLowerLeftTrapezoidIndex(), trapezoid.getLowerRightTrapezoidIndex()]) {
            if (lower <= 0) continue;
            const neighbour = this.trap(lower);
            if (neighbour.getUpperLeftTrapezoidIndex() === originalUpper) neighbour.setUpperLeftTrapezoidIndex(split);
            if (neighbour.getUpperRightTrapezoidIndex() === originalUpper) neighbour.setUpperRightTrapezoidIndex(split);
        }
    }

    /**
    Splits the trapezoid that contains the endpoint by a horizontal line. Its sink
    becomes a Y node.
    */
    private static splitTrapezoidAtEndpoint(index: number, segment: _TriangulationSegment, first: boolean): number {
        const endpoint = first ? segment.getStartPoint() : segment.getEndPoint();
        const other = first ? segment.getEndPoint() : segment.getStartPoint();
        const root = first ? segment.getStartPointQueryNode() : segment.getEndPointQueryNode();
        const upper = root!.locateEndpoint(endpoint, other),
            lower = _Construct.allocateTrapezoidIndex();
        if (lower < 0) return -1;
        const old = this.trap(upper),
            copy = new _TriangulationTrapezoid();
        copy.copyFrom(old);
        _Construct.setTrapezoidAt(lower, copy);
        old.getLowerPoint().set(endpoint);
        copy.getUpperPoint().set(endpoint);
        old.setLowerLeftTrapezoidIndex(lower);
        old.setLowerRightTrapezoidIndex(0);
        copy.setUpperLeftTrapezoidIndex(upper);
        copy.setUpperRightTrapezoidIndex(0);
        this.updateLowerNeighbourLinksAfterSplit(lower, upper);
        const upperSink = _Construct.allocateQueryNode(),
            lowerSink = _Construct.allocateQueryNode(),
            query = old.getSinkNode();
        if (!upperSink || !lowerSink || !query) return -1;
        query.setQueryNodeType(_Construct.T_Y);
        query.getSplitPoint().set(endpoint);
        query.setSegmentIndex(index);
        query.setLeftChild(lowerSink);
        query.setRightChild(upperSink);
        upperSink.setQueryNodeType(_Construct.T_SINK);
        upperSink.setTrapezoidIndex(upper);
        upperSink.setParent(query);
        lowerSink.setQueryNodeType(_Construct.T_SINK);
        lowerSink.setTrapezoidIndex(lower);
        lowerSink.setParent(query);
        old.setSinkNode(upperSink);
        copy.setSinkNode(lowerSink);
        return first ? lower : upper;
    }

    private static inserted(index: number, endpoint: number): boolean {
        const segment = _Construct.segmentAt(index);
        return _Construct
            .segmentAt(
                endpoint === _Construct.SEGMENT_FIRST_ENDPOINT
                    ? segment.getPreviousSegmentIndex()
                    : segment.getNextSegmentIndex(),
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
            const cell = this.trap(current);
            const candidates = [cell.getLowerLeftTrapezoidIndex(), cell.getLowerRightTrapezoidIndex()];
            const next =
                candidates.find(
                    (value) =>
                        value > 0 &&
                        (side === _Construct.S_LEFT
                            ? this.trap(value).getRightSegmentIndex()
                            : this.trap(value).getLeftSegmentIndex()) === segmentIndex,
                ) ?? 0;
            if (next <= 0) break;
            const following = this.trap(next);
            if (
                cell.getLeftSegmentIndex() !== following.getLeftSegmentIndex() ||
                cell.getRightSegmentIndex() !== following.getRightSegmentIndex()
            ) {
                current = next;
                continue;
            }
            const parent = following.getSinkNode()!.getParent()!;
            if (parent.getLeftChild() === following.getSinkNode()) parent.setLeftChild(cell.getSinkNode());
            else parent.setRightChild(cell.getSinkNode());
            for (const field of ["lowerLeftTrapezoidIndex", "lowerRightTrapezoidIndex"] as const) {
                cell[field] = following[field];
                if (cell[field] <= 0) continue;
                const neighbour = this.trap(cell[field]);
                if (neighbour.getUpperLeftTrapezoidIndex() === next) neighbour.setUpperLeftTrapezoidIndex(current);
                else if (neighbour.getUpperRightTrapezoidIndex() === next)
                    neighbour.setUpperRightTrapezoidIndex(current);
            }
            cell.getLowerPoint().set(following.getLowerPoint());
            following.setStatus(_Construct.ST_INVALID);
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
        let sk: _TriangulationTrapezoidQueryNode;
        let tfirstr = 0;
        let tlastr = 0;
        let i1: _TriangulationTrapezoidQueryNode;
        let i2: _TriangulationTrapezoidQueryNode;
        let t: number;
        let tn: number;
        let tribot = 0;
        const isSwapped = { value: false };
        let tmptriseg: number;

        const src = _Construct.segmentAt(segmentIndex);
        s.getStartPoint().set(src.getStartPoint());
        s.getEndPoint().set(src.getEndPoint());
        s.setInserted(src.isInserted());
        s.setStartPointQueryNode(src.getStartPointQueryNode());
        s.setEndPointQueryNode(src.getEndPointQueryNode());
        s.setNextSegmentIndex(src.getNextSegmentIndex());
        s.setPreviousSegmentIndex(src.getPreviousSegmentIndex());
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
            sk = this.trap(t).getSinkNode()!;
            i1 = _Construct.allocateQueryNode()!;
            i2 = _Construct.allocateQueryNode()!;

            sk.setQueryNodeType(_Construct.T_X);
            sk.setSegmentIndex(segmentIndex);
            sk.setLeftChild(i1);
            sk.setRightChild(i2);

            i1.setQueryNodeType(_Construct.T_SINK);
            i1.setTrapezoidIndex(t);
            i1.setParent(sk);

            i2.setQueryNodeType(_Construct.T_SINK);
            tn = _Construct.allocateTrapezoidIndex();
            if (tn < 0) return -1;
            _Construct.setTrapezoidAt(tn, new _TriangulationTrapezoid());
            i2.setTrapezoidIndex(tn);
            this.trap(tn).setStatus(_Construct.ST_VALID);
            i2.setParent(sk);

            if (t === tfirst) tfirstr = tn;
            if (_Construct.equalTo(this.trap(t).getLowerPoint(), this.trap(tlast).getLowerPoint())) tlastr = tn;

            this.trap(tn).copyFrom(this.trap(t));
            this.trap(t).setSinkNode(i1);
            this.trap(tn).setSinkNode(i2);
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
                    const lower = this.trap(this.trap(t).getLowerLeftTrapezoidIndex());
                    if (lower.getUpperLeftTrapezoidIndex() > 0 && lower.getUpperRightTrapezoidIndex() > 0) {
                        if (lower.getUpperLeftTrapezoidIndex() === t) {
                            lower.setSavedUpperNeighborIndex(lower.getUpperRightTrapezoidIndex());
                            lower.setSavedUpperNeighborSide(_Construct.S_LEFT);
                        } else {
                            lower.setSavedUpperNeighborIndex(lower.getUpperLeftTrapezoidIndex());
                            lower.setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    lower.setUpperLeftTrapezoidIndex(t);
                    lower.setUpperRightTrapezoidIndex(tn);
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
                    const lower = this.trap(this.trap(t).getLowerRightTrapezoidIndex());
                    if (lower.getUpperLeftTrapezoidIndex() > 0 && lower.getUpperRightTrapezoidIndex() > 0) {
                        if (lower.getUpperLeftTrapezoidIndex() === t) {
                            lower.setSavedUpperNeighborIndex(lower.getUpperRightTrapezoidIndex());
                            lower.setSavedUpperNeighborSide(_Construct.S_LEFT);
                        } else {
                            lower.setSavedUpperNeighborIndex(lower.getUpperLeftTrapezoidIndex());
                            lower.setSavedUpperNeighborSide(_Construct.S_RIGHT);
                        }
                    }
                    lower.setUpperLeftTrapezoidIndex(t);
                    lower.setUpperRightTrapezoidIndex(tn);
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
