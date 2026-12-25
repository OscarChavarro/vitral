package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

final class _TriangulationSegment {
    private Vector2Dd startPoint = new Vector2Dd();
    private Vector2Dd endPoint = new Vector2Dd();
    private boolean inserted;
    private _TriangulationTrapezoidQueryNode startPointQueryNode;
    private _TriangulationTrapezoidQueryNode endPointQueryNode;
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

    public _TriangulationTrapezoidQueryNode getStartPointQueryNode() {
        return startPointQueryNode;
    }

    public void setStartPointQueryNode(_TriangulationTrapezoidQueryNode value) {
        startPointQueryNode = value;
    }

    public _TriangulationTrapezoidQueryNode getEndPointQueryNode() {
        return endPointQueryNode;
    }

    public void setEndPointQueryNode(_TriangulationTrapezoidQueryNode value) {
        endPointQueryNode = value;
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
