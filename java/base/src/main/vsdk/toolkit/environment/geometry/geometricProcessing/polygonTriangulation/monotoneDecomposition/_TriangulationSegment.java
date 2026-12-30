package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

final class _TriangulationSegment {
    private Vector2Dd startPoint = new Vector2Dd();
    private Vector2Dd endPoint = new Vector2Dd();
    private boolean inserted;
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode startPointQueryNodeRef;
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode endPointQueryNodeRef;
    private int nextSegmentIndex;
    private int previousSegmentIndex;

    public Vector2Dd getStartPoint() {
        return startPoint;
    }

    public Vector2Dd getEndPoint() {
        return endPoint;
    }

    public boolean isInserted() {
        return inserted;
    }

    public void setInserted(boolean value) {
        inserted = value;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getStartPointQueryNode() {
        return startPointQueryNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setStartPointQueryNode(_TriangulationTrapezoidQueryNode valueRef) {
        startPointQueryNodeRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getEndPointQueryNode() {
        return endPointQueryNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setEndPointQueryNode(_TriangulationTrapezoidQueryNode valueRef) {
        endPointQueryNodeRef = valueRef;
    }

    public int getNextSegmentIndex() {
        return nextSegmentIndex;
    }

    public void setNextSegmentIndex(int value) {
        nextSegmentIndex = value;
    }

    public int getPreviousSegmentIndex() {
        return previousSegmentIndex;
    }

    public void setPreviousSegmentIndex(int value) {
        previousSegmentIndex = value;
    }
}
