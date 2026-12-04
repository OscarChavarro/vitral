import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import { _Construct } from "./_Construct.js";

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
export class _TriangulationTrapezoidQueryNode {
    public queryNodeType = 0;
    public segmentIndex = 0;
    public splitPoint = new Vector2Dd();
    public trapezoidIndex = 0;
    public parent: _TriangulationTrapezoidQueryNode | null = null;
    public leftChild: _TriangulationTrapezoidQueryNode | null = null;
    public rightChild: _TriangulationTrapezoidQueryNode | null = null;

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    public locateEndpoint(queryPoint: Vector2Dd, otherPoint: Vector2Dd): number {
        let node: _TriangulationTrapezoidQueryNode = this;
        while (node.queryNodeType !== _Construct.T_SINK) {
            let point = queryPoint;
            let isRight: boolean;
            if (node.queryNodeType === _Construct.T_Y) {
                if (_Construct.equalTo(queryPoint, node.splitPoint)) point = otherPoint;
                isRight = _Construct.greaterThan(point, node.splitPoint);
            } else {
                const key = _Construct.segmentAt(node.segmentIndex);
                if (_Construct.equalTo(queryPoint, key.startPoint) || _Construct.equalTo(queryPoint, key.endPoint)) {
                    point = otherPoint;
                }
                isRight = !_Construct.isLeftOfSegment(node.segmentIndex, point);
            }
            node = (isRight ? node.rightChild : node.leftChild)!;
        }
        return node.trapezoidIndex;
    }
}
