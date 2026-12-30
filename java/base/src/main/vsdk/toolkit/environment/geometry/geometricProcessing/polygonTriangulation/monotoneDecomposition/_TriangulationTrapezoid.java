package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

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
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode sinkNodeRef;
    private int savedUpperNeighborIndex;
    private int savedUpperNeighborSide;
    private int status = 1;

    /// BORROW: `otherRef`: valid during the call.
    void copyFrom(_TriangulationTrapezoid otherRef) {
        leftSegmentIndex = otherRef.leftSegmentIndex;
        rightSegmentIndex = otherRef.rightSegmentIndex;
        upperPoint.set(otherRef.upperPoint);
        lowerPoint.set(otherRef.lowerPoint);
        upperLeftTrapezoidIndex = otherRef.upperLeftTrapezoidIndex;
        upperRightTrapezoidIndex = otherRef.upperRightTrapezoidIndex;
        lowerLeftTrapezoidIndex = otherRef.lowerLeftTrapezoidIndex;
        lowerRightTrapezoidIndex = otherRef.lowerRightTrapezoidIndex;
        sinkNodeRef = otherRef.sinkNodeRef;
        savedUpperNeighborIndex = otherRef.savedUpperNeighborIndex;
        savedUpperNeighborSide = otherRef.savedUpperNeighborSide;
        status = otherRef.status;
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

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getSinkNode() {
        return sinkNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setSinkNode(_TriangulationTrapezoidQueryNode valueRef) {
        sinkNodeRef = valueRef;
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
