package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
final class _TriangulationTrapezoidQueryNode {
    private int queryNodeType;
    private int segmentIndex;
    private Vector2Dd splitPoint = new Vector2Dd();
    private int trapezoidIndex;
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode parentRef;
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode leftChildRef;
    /// ARENA: node of `_Construct.queryNodes`; released in `_Construct.resetTrapezoidQueryNodes`.
    private _TriangulationTrapezoidQueryNode rightChildRef;

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    /// BORROW: `queryPointRef`, `otherPointRef`: valid during the call.
    int locateEndpoint(Vector2Dd queryPointRef, Vector2Dd otherPointRef) {
        /// BORROW: `leftChildRef`, `rightChildRef`, this object; valid in this method.
        _TriangulationTrapezoidQueryNode nodeRef = this;
        while (nodeRef.queryNodeType != _Construct.T_SINK) {
            /// BORROW: parameter `queryPointRef`, parameter `otherPointRef`; valid in this method.
            Vector2Dd pointRef = queryPointRef;
            boolean isRight;
            if (nodeRef.queryNodeType == _Construct.T_Y) {
                if (_Construct.equalTo(queryPointRef, nodeRef.splitPoint)) pointRef = otherPointRef;
                isRight = _Construct.greaterThan(pointRef, nodeRef.splitPoint);
            }
            else {
                /// BORROW: result of `_Construct.segmentAt`; valid in this method.
                _TriangulationSegment keyRef = _Construct.segmentAt(nodeRef.segmentIndex);
                if (_Construct.equalTo(queryPointRef, keyRef.getStartPoint())
                    || _Construct.equalTo(queryPointRef, keyRef.getEndPoint())) {
                    pointRef = otherPointRef;
                }
                isRight = !_Construct.isLeftOf(nodeRef.segmentIndex, pointRef);
            }
            nodeRef = isRight ? nodeRef.rightChildRef : nodeRef.leftChildRef;
        }
        return nodeRef.trapezoidIndex;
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

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getParent() {
        return parentRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setParent(_TriangulationTrapezoidQueryNode valueRef) {
        parentRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getLeftChild() {
        return leftChildRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setLeftChild(_TriangulationTrapezoidQueryNode valueRef) {
        leftChildRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public _TriangulationTrapezoidQueryNode getRightChild() {
        return rightChildRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; released in
    /// `_Construct.resetTrapezoidQueryNodes`.
    public void setRightChild(_TriangulationTrapezoidQueryNode valueRef) {
        rightChildRef = valueRef;
    }
}
