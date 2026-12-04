package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import java.util.ArrayList;
import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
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

    public static int nextQueryNodeIndex;
    public static int nextTrapezoidIndex;
    public static ArrayList<_TriangulationTrapezoidQueryNode> queryNodes = new ArrayList<>();
    public static ArrayList<_TriangulationTrapezoid> trapezoids = new ArrayList<>();
    public static ArrayList<_TriangulationSegment> segments = new ArrayList<>();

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
    public static boolean greaterThan(Vector2Dd a, Vector2Dd b) {
        return a.y > b.y || (a.y == b.y && a.x > b.x);
    }

    public static boolean lessThan(Vector2Dd a, Vector2Dd b) {
        return greaterThan(b, a);
    }

    public static boolean greaterThanEqualTo(Vector2Dd a, Vector2Dd b) {
        return !greaterThan(b, a);
    }

    public static boolean equalTo(Vector2Dd a, Vector2Dd b) {
        return a.x == b.x && a.y == b.y;
    }

    /**
    Decision of the X nodes of [SEID1991].3.
    */
    public static boolean isLeftOf(int segmentIndex, Vector2Dd point) {
        _TriangulationSegment s = segments.get(segmentIndex);
        return isLeftOf(s.startPoint, s.endPoint, point);
    }

    /**
    @return true if the point is at the left of the line by the first two points,
    in any order, seen with the up direction up
    */
    public static boolean isLeftOf(Vector2Dd a, Vector2Dd b, Vector2Dd point) {
        return greaterThan(b, a)
            ? _PlanarPredicates.orientation(a, b, point) > 0
            : _PlanarPredicates.orientation(b, a, point) > 0;
    }

    public static _TriangulationSegment segmentAt(int index) { return segments.get(index); }
    public static void setSegmentInserted(int index, boolean value) { segments.get(index).hasBeenInserted = value; }

    /**
    A trapezoid is only missing when the contours are not valid.
    */
    public static _TriangulationTrapezoid trapezoidAt(int index) {
        if (index <= 0 || index >= trapezoids.size() || trapezoids.get(index) == null) {
            throw new VSDKFatalException(INVALID_CONTOURS);
        }
        return trapezoids.get(index);
    }

    public static void setTrapezoidAt(int index, _TriangulationTrapezoid trapezoid) { trapezoids.set(index, trapezoid); }

    public static _TriangulationTrapezoidQueryNode allocateQueryNode() {
        if (nextQueryNodeIndex < queryNodes.size()) {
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
    private static _TriangulationTrapezoidQueryNode initQueryStructure(int segmentIndex) {
        _TriangulationSegment s = segments.get(segmentIndex);
        nextQueryNodeIndex = 1;
        resetTrapezoids();
        resetTrapezoidQueryNodes();

        _TriangulationTrapezoidQueryNode i1 = allocateQueryNode();
        i1.queryNodeType = T_Y;
        boolean isUpward = greaterThan(s.endPoint, s.startPoint);
        i1.splitPoint.set(isUpward ? s.endPoint : s.startPoint);
        _TriangulationTrapezoidQueryNode root = i1;

        _TriangulationTrapezoidQueryNode i2 = allocateQueryNode();
        i1.rightChild = i2;
        i2.queryNodeType = T_SINK;
        i2.parent = i1;

        _TriangulationTrapezoidQueryNode i3 = allocateQueryNode();
        i1.leftChild = i3;
        i3.queryNodeType = T_Y;
        i3.splitPoint.set(isUpward ? s.startPoint : s.endPoint);
        i3.parent = i1;

        _TriangulationTrapezoidQueryNode i4 = allocateQueryNode();
        i3.leftChild = i4;
        i4.queryNodeType = T_SINK;
        i4.parent = i3;

        _TriangulationTrapezoidQueryNode i5 = allocateQueryNode();
        i3.rightChild = i5;
        i5.queryNodeType = T_X;
        i5.segmentIndex = segmentIndex;
        i5.parent = i3;

        _TriangulationTrapezoidQueryNode i6 = allocateQueryNode();
        i5.leftChild = i6;
        i6.queryNodeType = T_SINK;
        i6.parent = i5;

        _TriangulationTrapezoidQueryNode i7 = allocateQueryNode();
        i5.rightChild = i7;
        i7.queryNodeType = T_SINK;
        i7.parent = i5;

        int t1 = nextTrapezoidIndex++;
        int t2 = nextTrapezoidIndex++;
        int t3 = nextTrapezoidIndex++;
        int t4 = nextTrapezoidIndex++;
        trapezoids.set(t1, new _TriangulationTrapezoid());
        trapezoids.set(t2, new _TriangulationTrapezoid());
        trapezoids.set(t3, new _TriangulationTrapezoid());
        trapezoids.set(t4, new _TriangulationTrapezoid());

        trapezoids.get(t1).upperPoint.set(i1.splitPoint);
        trapezoids.get(t2).upperPoint.set(i1.splitPoint);
        trapezoids.get(t4).lowerPoint.set(i1.splitPoint);
        trapezoids.get(t1).lowerPoint.set(i3.splitPoint);
        trapezoids.get(t2).lowerPoint.set(i3.splitPoint);
        trapezoids.get(t3).upperPoint.set(i3.splitPoint);
        trapezoids.get(t4).upperPoint.set(TRIANGULATION_INFINITY, TRIANGULATION_INFINITY);
        trapezoids.get(t3).lowerPoint.set(-TRIANGULATION_INFINITY, -TRIANGULATION_INFINITY);

        trapezoids.get(t1).rightSegmentIndex = segmentIndex;
        trapezoids.get(t2).leftSegmentIndex = segmentIndex;
        trapezoids.get(t1).upperLeftTrapezoidIndex = t4;
        trapezoids.get(t2).upperLeftTrapezoidIndex = t4;
        trapezoids.get(t1).lowerLeftTrapezoidIndex = t3;
        trapezoids.get(t2).lowerLeftTrapezoidIndex = t3;
        trapezoids.get(t4).lowerLeftTrapezoidIndex = t1;
        trapezoids.get(t3).upperLeftTrapezoidIndex = t1;
        trapezoids.get(t4).lowerRightTrapezoidIndex = t2;
        trapezoids.get(t3).upperRightTrapezoidIndex = t2;

        trapezoids.get(t1).sinkNode = i6;
        trapezoids.get(t2).sinkNode = i7;
        trapezoids.get(t3).sinkNode = i4;
        trapezoids.get(t4).sinkNode = i2;

        trapezoids.get(t1).status = ST_VALID;
        trapezoids.get(t2).status = ST_VALID;
        trapezoids.get(t3).status = ST_VALID;
        trapezoids.get(t4).status = ST_VALID;

        i2.trapezoidIndex = t4;
        i4.trapezoidIndex = t3;
        i6.trapezoidIndex = t1;
        i7.trapezoidIndex = t2;

        s.hasBeenInserted = true;
        return root;
    }

    /**
    @return trapezoid that contains the end of the segment, next to the segment.
    As the segment does not cross the ones of S, it only leaves each trapezoid
    through its lower side, or through its upper one if the segment goes up.
    */
    private static int traceSegment(_TriangulationSegment s, int trapezoidIndex) {
        boolean isUpward = greaterThan(s.endPoint, s.startPoint);
        int current = trapezoidIndex;

        for (int steps = 0; steps < trapezoids.size(); steps++) {
            _TriangulationTrapezoid t = trapezoidAt(current);
            Vector2Dd side = isUpward ? t.upperPoint : t.lowerPoint;
            if (!(isUpward ? greaterThan(s.endPoint, side) : greaterThan(side, s.endPoint))) {
                return current;
            }
            int left = isUpward ? t.upperLeftTrapezoidIndex : t.lowerLeftTrapezoidIndex;
            int right = isUpward ? t.upperRightTrapezoidIndex : t.lowerRightTrapezoidIndex;
            if (left > 0 && right > 0) {
                // The two neighbours meet at the vertex of this side
                current = isLeftOf(s.startPoint, s.endPoint, side) ? right : left;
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
            last = segments.get(first).previousSegmentIndex;
            int current = 0;
            for (int i = first; i <= last; i++) {
                _TriangulationSegment s = segments.get(i);
                if (s.hasBeenInserted) {
                    current = 0;
                    continue;
                }
                if (current == 0) {
                    current = s.startPointQueryNode.locateEndpoint(s.startPoint, s.endPoint);
                }
                s.startPointQueryNode = trapezoidAt(current).sinkNode;
                current = traceSegment(s, current);
                s.endPointQueryNode = trapezoidAt(current).sinkNode;
            }
        }
    }

    /**
    Steps 2 to 4 of [SEID1991].3. The order of the segments, step 1, has to be
    ready in _RandomSegmentOrder.
    */
    public static int constructTrapezoids(int nseg) {
        prepareStorage(nseg);
        _TriangulationTrapezoidQueryNode root = initQueryStructure(_RandomSegmentOrder.chooseSegment());

        for (int i = 1; i <= nseg; i++) {
            segments.get(i).startPointQueryNode = root;
            segments.get(i).endPointQueryNode = root;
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
}
