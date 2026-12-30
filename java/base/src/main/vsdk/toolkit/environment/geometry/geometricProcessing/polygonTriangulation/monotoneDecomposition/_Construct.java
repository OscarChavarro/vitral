package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.basicTriangulationRoutines.planar._PlanarPredicates;

/**
Trapezoidation T(S) of a set of segments and its query structure Q(S), built as
in the algorithm of [SEID1991].3.
*/
public final class _Construct {
    public static final String INVALID_CONTOURS =
        "The polygon has contours that cross, overlap or touch";

    public static final int T_X = 1;
    public static final int T_Y = 2;
    public static final int T_SINK = 3;

    public static final int SEGMENT_FIRST_ENDPOINT = 1;
    public static final int SEGMENT_LAST_ENDPOINT = 2;

    public static final int TRIANGULATION_INFINITY = 1 << 30;

    public static final int S_LEFT = 1;
    public static final int S_RIGHT = 2;

    public static final int ST_VALID = 1;
    public static final int ST_INVALID = 2;

    private static int nextQueryNodeIndex;
    private static int nextTrapezoidIndex;
    /// OWN: the elements belong to this object; released with it, or in
    /// `_Construct.resetTrapezoidQueryNodes`.
    private static ArrayList<_TriangulationTrapezoidQueryNode> queryNodes = new ArrayList<>();
    /// OWN: the elements belong to this object; released with it, or in
    /// `_Construct.resetTrapezoids`.
    private static ArrayList<_TriangulationTrapezoid> trapezoids = new ArrayList<>();
    private static ArrayList<_TriangulationSegment> segments = new ArrayList<>();

    private _Construct() {}

    public static void resetTrapezoidQueryNodes() {
        for (int i = 0; i < queryNodes.size(); i++) {
            queryNodes.set(i, null);
        }
        nextQueryNodeIndex = 1;
    }

    public static void resetTrapezoids() {
        for (int i = 0; i < trapezoids.size(); i++) {
            trapezoids.set(i, null);
        }
        nextTrapezoidIndex = 1;
    }

    public static void prepareStorage(int nseg) {
        int segCapacity = nseg + 1;
        int trapCapacity = 16 * nseg + 16;
        int queryCapacity = 32 * nseg + 32;

        if (segments.size() != segCapacity) {
            segments.clear();
            for (int i = 0; i < segCapacity; ++i) segments.add(new _TriangulationSegment());
        }

        if (trapezoids.size() != trapCapacity) {
            trapezoids.clear();
            for (int i = 0; i < trapCapacity; ++i) trapezoids.add(null);
        } else {
            for (int i = 0; i < trapezoids.size(); ++i) trapezoids.set(i, null);
        }

        if (queryNodes.size() != queryCapacity) {
            queryNodes.clear();
            for (int i = 0; i < queryCapacity; ++i) queryNodes.add(null);
        } else {
            for (int i = 0; i < queryNodes.size(); ++i) queryNodes.set(i, null);
        }

        nextQueryNodeIndex = 1;
        nextTrapezoidIndex = 1;
    }

    /**
    Order of the points of [SEID1991].2: by y, and from left to right for the same
    y. It is exact, so two different points never have the same height.
    */
    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean greaterThan(Vector2Dd aRef, Vector2Dd bRef) {
        return aRef.y() > bRef.y() || (aRef.y() == bRef.y() && aRef.x() > bRef.x());
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean lessThan(Vector2Dd aRef, Vector2Dd bRef) {
        return greaterThan(bRef, aRef);
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean greaterThanEqualTo(Vector2Dd aRef, Vector2Dd bRef) {
        return !greaterThan(bRef, aRef);
    }

    /// BORROW: `aRef`, `bRef`: valid during the call.
    public static boolean equalTo(Vector2Dd aRef, Vector2Dd bRef) {
        return aRef.x() == bRef.x() && aRef.y() == bRef.y();
    }

    /**
    Decision of the X nodes of [SEID1991].3.
    */
    /// BORROW: `pointRef`: valid during the call.
    public static boolean isLeftOf(int segmentIndex, Vector2Dd pointRef) {
        /// BORROW: element of `segments`; valid in this method.
        _TriangulationSegment sRef = segments.get(segmentIndex);
        return isLeftOf(sRef.getStartPoint(), sRef.getEndPoint(), pointRef);
    }

    /**
    @return true if the point is at the left of the line by the first two points,
    in any order, seen with the up direction up
    */
    /// BORROW: `aRef`, `bRef`, `pointRef`: valid during the call.
    public static boolean isLeftOf(Vector2Dd aRef, Vector2Dd bRef, Vector2Dd pointRef) {
        return greaterThan(bRef, aRef)
            ? _PlanarPredicates.orientation(aRef, bRef, pointRef) > 0
            : _PlanarPredicates.orientation(bRef, aRef, pointRef) > 0;
    }

    public static _TriangulationSegment segmentAt(int index) { return segments.get(index); }
    public static void setSegmentInserted(int index, boolean value) { segments.get(index).setInserted(value); }

    /**
    A trapezoid is only missing when the contours are not valid.
    */
    /// ARENA (return): trapezoid of `_Construct.trapezoids`; released in
    /// `_Construct.resetTrapezoids`.
    public static _TriangulationTrapezoid trapezoidAt(int index) {
        if (index <= 0 || index >= trapezoids.size() || trapezoids.get(index) == null) {
            throw new VSDKFatalException(INVALID_CONTOURS);
        }
        return trapezoids.get(index);
    }

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public static _TriangulationTrapezoidQueryNode allocateQueryNode() {
        if (nextQueryNodeIndex < queryNodes.size()) {
            /// OWN: handed to list `queryNodes`, returned to the caller.
            _TriangulationTrapezoidQueryNode n = new _TriangulationTrapezoidQueryNode();
            queryNodes.set(nextQueryNodeIndex, n);
            nextQueryNodeIndex++;
            return n;
        }
        return null;
    }

    public static int allocateTrapezoidIndex() {
        if (nextTrapezoidIndex >= trapezoids.size()) return -1;
        return nextTrapezoidIndex++;
    }

    /**
    Step 2 of [SEID1991].3: T(S) and Q(S) for only one segment.
    */
    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    private static _TriangulationTrapezoidQueryNode initQueryStructure(int segmentIndex) {
        /// BORROW: element of `segments`; valid in this method.
        _TriangulationSegment sRef = segments.get(segmentIndex);
        nextQueryNodeIndex = 1;
        resetTrapezoids();
        resetTrapezoidQueryNodes();

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i1Ref = allocateQueryNode();
        i1Ref.setQueryNodeType(T_Y);
        boolean isUpward = greaterThan(sRef.getEndPoint(), sRef.getStartPoint());
        i1Ref.getSplitPoint().set(isUpward ? sRef.getEndPoint() : sRef.getStartPoint());
        /// BORROW: `i1Ref`; valid in this method.
        _TriangulationTrapezoidQueryNode rootRef = i1Ref;

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i2Ref = allocateQueryNode();
        i1Ref.setRightChild(i2Ref);
        i2Ref.setQueryNodeType(T_SINK);
        i2Ref.setParent(i1Ref);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i3Ref = allocateQueryNode();
        i1Ref.setLeftChild(i3Ref);
        i3Ref.setQueryNodeType(T_Y);
        i3Ref.getSplitPoint().set(isUpward ? sRef.getStartPoint() : sRef.getEndPoint());
        i3Ref.setParent(i1Ref);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i4Ref = allocateQueryNode();
        i3Ref.setLeftChild(i4Ref);
        i4Ref.setQueryNodeType(T_SINK);
        i4Ref.setParent(i3Ref);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i5Ref = allocateQueryNode();
        i3Ref.setRightChild(i5Ref);
        i5Ref.setQueryNodeType(T_X);
        i5Ref.setSegmentIndex(segmentIndex);
        i5Ref.setParent(i3Ref);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i6Ref = allocateQueryNode();
        i5Ref.setLeftChild(i6Ref);
        i6Ref.setQueryNodeType(T_SINK);
        i6Ref.setParent(i5Ref);

        /// BORROW: result of `_Construct.allocateQueryNode`; valid in this method.
        _TriangulationTrapezoidQueryNode i7Ref = allocateQueryNode();
        i5Ref.setRightChild(i7Ref);
        i7Ref.setQueryNodeType(T_SINK);
        i7Ref.setParent(i5Ref);

        int t1 = nextTrapezoidIndex++;
        int t2 = nextTrapezoidIndex++;
        int t3 = nextTrapezoidIndex++;
        int t4 = nextTrapezoidIndex++;
        trapezoids.set(t1, new _TriangulationTrapezoid());
        trapezoids.set(t2, new _TriangulationTrapezoid());
        trapezoids.set(t3, new _TriangulationTrapezoid());
        trapezoids.set(t4, new _TriangulationTrapezoid());

        trapezoids.get(t1).getUpperPoint().set(i1Ref.getSplitPoint());
        trapezoids.get(t2).getUpperPoint().set(i1Ref.getSplitPoint());
        trapezoids.get(t4).getLowerPoint().set(i1Ref.getSplitPoint());
        trapezoids.get(t1).getLowerPoint().set(i3Ref.getSplitPoint());
        trapezoids.get(t2).getLowerPoint().set(i3Ref.getSplitPoint());
        trapezoids.get(t3).getUpperPoint().set(i3Ref.getSplitPoint());
        trapezoids.get(t4).getUpperPoint().set(TRIANGULATION_INFINITY, TRIANGULATION_INFINITY);
        trapezoids.get(t3).getLowerPoint().set(-TRIANGULATION_INFINITY, -TRIANGULATION_INFINITY);

        trapezoids.get(t1).setRightSegmentIndex(segmentIndex);
        trapezoids.get(t2).setLeftSegmentIndex(segmentIndex);
        trapezoids.get(t1).setUpperLeftTrapezoidIndex(t4);
        trapezoids.get(t2).setUpperLeftTrapezoidIndex(t4);
        trapezoids.get(t1).setLowerLeftTrapezoidIndex(t3);
        trapezoids.get(t2).setLowerLeftTrapezoidIndex(t3);
        trapezoids.get(t4).setLowerLeftTrapezoidIndex(t1);
        trapezoids.get(t3).setUpperLeftTrapezoidIndex(t1);
        trapezoids.get(t4).setLowerRightTrapezoidIndex(t2);
        trapezoids.get(t3).setUpperRightTrapezoidIndex(t2);

        trapezoids.get(t1).setSinkNode(i6Ref);
        trapezoids.get(t2).setSinkNode(i7Ref);
        trapezoids.get(t3).setSinkNode(i4Ref);
        trapezoids.get(t4).setSinkNode(i2Ref);

        trapezoids.get(t1).setStatus(ST_VALID);
        trapezoids.get(t2).setStatus(ST_VALID);
        trapezoids.get(t3).setStatus(ST_VALID);
        trapezoids.get(t4).setStatus(ST_VALID);

        i2Ref.setTrapezoidIndex(t4);
        i4Ref.setTrapezoidIndex(t3);
        i6Ref.setTrapezoidIndex(t1);
        i7Ref.setTrapezoidIndex(t2);

        sRef.setInserted(true);
        return rootRef;
    }

    /**
    @return trapezoid that contains the end of the segment, next to the segment.
    As the segment does not cross the ones of S, it only leaves each trapezoid
    through its lower side, or through its upper one if the segment goes up.
    */
    /// BORROW: `sRef`: valid during the call.
    private static int traceSegment(_TriangulationSegment sRef, int trapezoidIndex) {
        boolean isUpward = greaterThan(sRef.getEndPoint(), sRef.getStartPoint());
        int current = trapezoidIndex;

        for (int steps = 0; steps < trapezoids.size(); steps++) {
            /// BORROW: result of `_Construct.trapezoidAt`; valid in this method.
            _TriangulationTrapezoid tRef = trapezoidAt(current);
            /// BORROW: `getLowerPoint`, `getUpperPoint`; valid in this method.
            Vector2Dd sideRef = isUpward ? tRef.getUpperPoint() : tRef.getLowerPoint();
            if (!(isUpward ? greaterThan(sRef.getEndPoint(), sideRef) : greaterThan(sideRef, sRef.getEndPoint()))) {
                return current;
            }
            int left = isUpward ? tRef.getUpperLeftTrapezoidIndex() : tRef.getLowerLeftTrapezoidIndex();
            int right = isUpward ? tRef.getUpperRightTrapezoidIndex() : tRef.getLowerRightTrapezoidIndex();
            if (left > 0 && right > 0) {
                // The two neighbours meet at the vertex of this side
                current = isLeftOf(sRef.getStartPoint(), sRef.getEndPoint(), sideRef) ? right : left;
            }
            else {
                current = (left > 0) ? left : right;
            }
        }
        throw new VSDKFatalException(INVALID_CONTOURS);
    }

    /**
    Step 3.2 of [SEID1991].3: traces the contours through T(S), to find the
    trapezoids of the endpoints of the segments that are not inserted yet. The
    query structure is only used where a trace starts: at a vertex of T(S), from
    the trapezoid that the previous trace found for it, or at the first vertex of
    a contour, as in the theorem 3.
    */
    private static void traceContours(int nseg) {
        int last;
        for (int first = 1; first <= nseg; first = last + 1) {
            last = segments.get(first).getPreviousSegmentIndex();
            int current = 0;
            for (int i = first; i <= last; i++) {
                /// BORROW: element of `segments`; valid in this method.
                _TriangulationSegment sRef = segments.get(i);
                if (sRef.isInserted()) {
                    current = 0;
                    continue;
                }
                if (current == 0) {
                    current = sRef.getStartPointQueryNode().locateEndpoint(sRef.getStartPoint(), sRef.getEndPoint());
                }
                sRef.setStartPointQueryNode(trapezoidAt(current).getSinkNode());
                current = traceSegment(sRef, current);
                sRef.setEndPointQueryNode(trapezoidAt(current).getSinkNode());
            }
        }
    }

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    public static int constructTrapezoids(int nseg) {
        prepareStorage(nseg);
        /// BORROW: result of `_Construct.initQueryStructure`; valid in this method.
        _TriangulationTrapezoidQueryNode rootRef = initQueryStructure(_RandomSegmentOrder.chooseSegment());

        for (int i = 1; i <= nseg; i++) {
            segments.get(i).setStartPointQueryNode(rootRef);
            segments.get(i).setEndPointQueryNode(rootRef);
        }

        // Step 3
        int logStar = _InsertionBatchSchedule.mathLogStarN(nseg);
        for (int h = 1; h <= logStar; h++) {
            // Step 3.1
            for (int i = _InsertionBatchSchedule.mathN(nseg, h - 1) + 1;
                 i <= _InsertionBatchSchedule.mathN(nseg, h); i++) {
                _IncrementalSegmentInserter.addSegment(_RandomSegmentOrder.chooseSegment());
            }
            traceContours(nseg);
        }

        // Step 4
        for (int i = _InsertionBatchSchedule.mathN(nseg, logStar) + 1; i <= nseg; i++) {
            _IncrementalSegmentInserter.addSegment(_RandomSegmentOrder.chooseSegment());
        }
        return 0;
    }

    public static ArrayList<_TriangulationTrapezoid> getTrapezoids()
    {
        return trapezoids;
    }

    public static ArrayList<_TriangulationSegment> getSegments()
    {
        return segments;
    }
}
