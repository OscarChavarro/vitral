package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
final class _TriangulationTrapezoidQueryNode {
    private int queryNodeType;
    private int segmentIndex;
    private Vector2Dd splitPoint = new Vector2Dd();
    private int trapezoidIndex;
    private _TriangulationTrapezoidQueryNode parent;
    private _TriangulationTrapezoidQueryNode leftChild;
    private _TriangulationTrapezoidQueryNode rightChild;

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    int locateEndpoint(Vector2Dd queryPoint, Vector2Dd otherPoint) {
        _TriangulationTrapezoidQueryNode node = this;
        while (node.queryNodeType != _Construct.T_SINK) {
            Vector2Dd point = queryPoint;
            boolean isRight;
            if (node.queryNodeType == _Construct.T_Y) {
                if (_Construct.equalTo(queryPoint, node.splitPoint)) point = otherPoint;
                isRight = _Construct.greaterThan(point, node.splitPoint);
            }
            else {
                _TriangulationSegment key = _Construct.segmentAt(node.segmentIndex);
                if (_Construct.equalTo(queryPoint, key.getStartPoint())
                    || _Construct.equalTo(queryPoint, key.getEndPoint())) {
                    point = otherPoint;
                }
                isRight = !_Construct.isLeftOf(node.segmentIndex, point);
            }
            node = isRight ? node.rightChild : node.leftChild;
        }
        return node.trapezoidIndex;
    }

    public int getQueryNodeType() {
        return queryNodeType;
    }

    public void setQueryNodeType(int value) {
        queryNodeType = value;
    }

    public int getSegmentIndex() {
        return segmentIndex;
    }

    public void setSegmentIndex(int value) {
        segmentIndex = value;
    }

    public Vector2Dd getSplitPoint() {
        return splitPoint;
    }

    public int getTrapezoidIndex() {
        return trapezoidIndex;
    }

    public void setTrapezoidIndex(int value) {
        trapezoidIndex = value;
    }

    public _TriangulationTrapezoidQueryNode getParent() {
        return parent;
    }

    public void setParent(_TriangulationTrapezoidQueryNode value) {
        parent = value;
    }

    public _TriangulationTrapezoidQueryNode getLeftChild() {
        return leftChild;
    }

    public void setLeftChild(_TriangulationTrapezoidQueryNode value) {
        leftChild = value;
    }

    public _TriangulationTrapezoidQueryNode getRightChild() {
        return rightChild;
    }

    public void setRightChild(_TriangulationTrapezoidQueryNode value) {
        rightChild = value;
    }
}
