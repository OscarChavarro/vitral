package vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition;

import vsdk.toolkit.common.linealAlgebra.Vector2Dd;

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
final class _TriangulationTrapezoidQueryNode {
    int queryNodeType;
    int segmentIndex;
    Vector2Dd splitPoint = new Vector2Dd();
    int trapezoidIndex;
    _TriangulationTrapezoidQueryNode parent;
    _TriangulationTrapezoidQueryNode leftChild;
    _TriangulationTrapezoidQueryNode rightChild;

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
                if (_Construct.equalTo(queryPoint, key.startPoint)
                    || _Construct.equalTo(queryPoint, key.endPoint)) {
                    point = otherPoint;
                }
                isRight = !_Construct.isLeftOf(node.segmentIndex, point);
            }
            node = isRight ? node.rightChild : node.leftChild;
        }
        return node.trapezoidIndex;
    }
}
