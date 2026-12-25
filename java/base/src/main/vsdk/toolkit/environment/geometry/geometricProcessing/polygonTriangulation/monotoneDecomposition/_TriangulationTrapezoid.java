package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

final class _TriangulationTrapezoid {
    // [SEID1991].3 Bounding segment indices. The original reference allocates
    // the trapezoid table with calloc, so unassigned bounding segments default
    // to 0, which is the reserved zeroed "no segment" slot (segmentAt(0)). All
    // logic compares these fields with > 0 / <= 0, so 0 behaves as "absent"
    // while keeping segmentAt() in bounds for degenerate trapezoids (a negative
    // sentinel would index out of the segment table and crash).
    private int leftSegmentIndex = 0;
    private int rightSegmentIndex = 0;
    private Vector2Dd upperPoint = new Vector2Dd();
    private Vector2Dd lowerPoint = new Vector2Dd();
    private int upperLeftTrapezoidIndex;
    private int upperRightTrapezoidIndex;
    private int lowerLeftTrapezoidIndex;
    private int lowerRightTrapezoidIndex;
    private _TriangulationTrapezoidQueryNode sinkNode;
    private int savedUpperNeighborIndex;
    private int savedUpperNeighborSide;
    private int status = 1;

    void copyFrom(_TriangulationTrapezoid other) {
        leftSegmentIndex = other.leftSegmentIndex;
        rightSegmentIndex = other.rightSegmentIndex;
        upperPoint.set(other.upperPoint);
        lowerPoint.set(other.lowerPoint);
        upperLeftTrapezoidIndex = other.upperLeftTrapezoidIndex;
        upperRightTrapezoidIndex = other.upperRightTrapezoidIndex;
        lowerLeftTrapezoidIndex = other.lowerLeftTrapezoidIndex;
        lowerRightTrapezoidIndex = other.lowerRightTrapezoidIndex;
        sinkNode = other.sinkNode;
        savedUpperNeighborIndex = other.savedUpperNeighborIndex;
        savedUpperNeighborSide = other.savedUpperNeighborSide;
        status = other.status;
    }

    int insidePolygon() {
        int rightBoundarySegmentIndex = this.rightSegmentIndex;

        if (status == _Construct.ST_INVALID) return 0;
        if ((leftSegmentIndex <= 0) || (rightBoundarySegmentIndex <= 0)) return 0;
        if (((upperLeftTrapezoidIndex <= 0) && (upperRightTrapezoidIndex <= 0)) ||
            ((lowerLeftTrapezoidIndex <= 0) && (lowerRightTrapezoidIndex <= 0))) {
            return _Construct.greaterThan(
                _Construct.segmentAt(rightBoundarySegmentIndex).getEndPoint(),
                _Construct.segmentAt(rightBoundarySegmentIndex).getStartPoint()) ? 1 : 0;
        }
        return 0;
    }

    public int getLeftSegmentIndex() {
        return leftSegmentIndex;
    }

    public void setLeftSegmentIndex(int value) {
        leftSegmentIndex = value;
    }

    public int getRightSegmentIndex() {
        return rightSegmentIndex;
    }

    public void setRightSegmentIndex(int value) {
        rightSegmentIndex = value;
    }

    public Vector2Dd getUpperPoint() {
        return upperPoint;
    }

    public Vector2Dd getLowerPoint() {
        return lowerPoint;
    }

    public int getUpperLeftTrapezoidIndex() {
        return upperLeftTrapezoidIndex;
    }

    public void setUpperLeftTrapezoidIndex(int value) {
        upperLeftTrapezoidIndex = value;
    }

    public int getUpperRightTrapezoidIndex() {
        return upperRightTrapezoidIndex;
    }

    public void setUpperRightTrapezoidIndex(int value) {
        upperRightTrapezoidIndex = value;
    }

    public int getLowerLeftTrapezoidIndex() {
        return lowerLeftTrapezoidIndex;
    }

    public void setLowerLeftTrapezoidIndex(int value) {
        lowerLeftTrapezoidIndex = value;
    }

    public int getLowerRightTrapezoidIndex() {
        return lowerRightTrapezoidIndex;
    }

    public void setLowerRightTrapezoidIndex(int value) {
        lowerRightTrapezoidIndex = value;
    }

    public _TriangulationTrapezoidQueryNode getSinkNode() {
        return sinkNode;
    }

    public void setSinkNode(_TriangulationTrapezoidQueryNode value) {
        sinkNode = value;
    }

    public int getSavedUpperNeighborIndex() {
        return savedUpperNeighborIndex;
    }

    public void setSavedUpperNeighborIndex(int value) {
        savedUpperNeighborIndex = value;
    }

    public int getSavedUpperNeighborSide() {
        return savedUpperNeighborSide;
    }

    public void setSavedUpperNeighborSide(int value) {
        savedUpperNeighborSide = value;
    }

    public int getStatus() {
        return status;
    }

    public void setStatus(int value) {
        status = value;
    }
}
