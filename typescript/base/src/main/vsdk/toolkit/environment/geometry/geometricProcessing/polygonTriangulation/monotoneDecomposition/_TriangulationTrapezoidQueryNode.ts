import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import { _Construct } from "./_Construct.js";

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
export class _TriangulationTrapezoidQueryNode {
    private queryNodeType = 0;
    private segmentIndex = 0;
    private splitPoint = new Vector2Dd();
    private trapezoidIndex = 0;
    private parent: _TriangulationTrapezoidQueryNode | null = null;
    private leftChild: _TriangulationTrapezoidQueryNode | null = null;
    private rightChild: _TriangulationTrapezoidQueryNode | null = null;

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
                if (
                    _Construct.equalTo(queryPoint, key.getStartPoint()) ||
                    _Construct.equalTo(queryPoint, key.getEndPoint())
                ) {
                    point = otherPoint;
                }
                isRight = !_Construct.isLeftOfSegment(node.segmentIndex, point);
            }
            node = (isRight ? node.rightChild : node.leftChild)!;
        }
        return node.trapezoidIndex;
    }

    public getQueryNodeType(): number {
        return this.queryNodeType;
    }

    public setQueryNodeType(value: number): void {
        this.queryNodeType = value;
    }

    public getSegmentIndex(): number {
        return this.segmentIndex;
    }

    public setSegmentIndex(value: number): void {
        this.segmentIndex = value;
    }

    public getSplitPoint(): Vector2Dd {
        return this.splitPoint;
    }

    public getTrapezoidIndex(): number {
        return this.trapezoidIndex;
    }

    public setTrapezoidIndex(value: number): void {
        this.trapezoidIndex = value;
    }

    public getParent(): _TriangulationTrapezoidQueryNode | null {
        return this.parent;
    }

    public setParent(value: _TriangulationTrapezoidQueryNode | null): void {
        this.parent = value;
    }

    public getLeftChild(): _TriangulationTrapezoidQueryNode | null {
        return this.leftChild;
    }

    public setLeftChild(value: _TriangulationTrapezoidQueryNode | null): void {
        this.leftChild = value;
    }

    public getRightChild(): _TriangulationTrapezoidQueryNode | null {
        return this.rightChild;
    }

    public setRightChild(value: _TriangulationTrapezoidQueryNode | null): void {
        this.rightChild = value;
    }
}
