import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _Construct } from "./_Construct.js";

/**
Node of the query structure Q(S) of [SEID1991].3.
*/
export class _TriangulationTrapezoidQueryNode {
    private queryNodeType = 0;
    private segmentIndex = 0;
    private splitPoint = new Vector2Dd();
    private trapezoidIndex = 0;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private parentRef: _TriangulationTrapezoidQueryNode | null = null;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private leftChildRef: _TriangulationTrapezoidQueryNode | null = null;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private rightChildRef: _TriangulationTrapezoidQueryNode | null = null;

    /**
    A vertex of T(S) belongs to several trapezoids: the one that is found is the
    one where the segment to the other point starts.
    */
    public locateEndpoint(queryPoint: Vector2Dd, otherPoint: Vector2Dd): number {
        /// BORROW: this object, attribute `rightChildRef`, attribute `leftChildRef`; valid in this function
        let nodeRef: _TriangulationTrapezoidQueryNode = this;
        while (nodeRef.queryNodeType !== _Construct.T_SINK) {
            let point = queryPoint;
            let isRight: boolean;
            if (nodeRef.queryNodeType === _Construct.T_Y) {
                if (_Construct.equalTo(queryPoint, nodeRef.splitPoint)) point = otherPoint;
                isRight = _Construct.greaterThan(point, nodeRef.splitPoint);
            } else {
                /// BORROW: result of `_Construct.segmentAt`; valid in this function
                const keyRef = _Construct.segmentAt(nodeRef.segmentIndex);
                if (
                    _Construct.equalTo(queryPoint, keyRef.getStartPoint()) ||
                    _Construct.equalTo(queryPoint, keyRef.getEndPoint())
                ) {
                    point = otherPoint;
                }
                isRight = !_Construct.isLeftOfSegment(nodeRef.segmentIndex, point);
            }
            nodeRef = (isRight ? nodeRef.rightChildRef : nodeRef.leftChildRef)!;
        }
        return nodeRef.trapezoidIndex;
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

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getParent(): _TriangulationTrapezoidQueryNode | null {
        return this.parentRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setParent(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.parentRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getLeftChild(): _TriangulationTrapezoidQueryNode | null {
        return this.leftChildRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setLeftChild(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.leftChildRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getRightChild(): _TriangulationTrapezoidQueryNode | null {
        return this.rightChildRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setRightChild(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.rightChildRef = valueRef;
    }
}
