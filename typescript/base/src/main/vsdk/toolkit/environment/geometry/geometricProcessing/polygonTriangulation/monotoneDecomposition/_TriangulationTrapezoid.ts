import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _Construct } from "./_Construct.js";
import type { _TriangulationTrapezoidQueryNode } from "./_TriangulationTrapezoidQueryNode.js";
export class _TriangulationTrapezoid {
    private leftSegmentIndex = 0;
    private rightSegmentIndex = 0;
    private upperPoint = new Vector2Dd();
    private lowerPoint = new Vector2Dd();
    private upperLeftTrapezoidIndex = 0;
    private upperRightTrapezoidIndex = 0;
    private lowerLeftTrapezoidIndex = 0;
    private lowerRightTrapezoidIndex = 0;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private sinkNodeRef: _TriangulationTrapezoidQueryNode | null = null;
    private savedUpperNeighborIndex = 0;
    private savedUpperNeighborSide = 0;
    private status = _Construct.ST_VALID;
    /// BORROW: `xRef`: valid during the call
    public copyFrom(xRef: _TriangulationTrapezoid): void {
        Object.assign(this, xRef);
        this.upperPoint = new Vector2Dd(xRef.upperPoint);
        this.lowerPoint = new Vector2Dd(xRef.lowerPoint);
    }
    public insidePolygon(): number {
        if (this.status === _Construct.ST_INVALID || this.leftSegmentIndex <= 0 || this.rightSegmentIndex <= 0)
            return 0;
        if (
            (this.upperLeftTrapezoidIndex <= 0 && this.upperRightTrapezoidIndex <= 0) ||
            (this.lowerLeftTrapezoidIndex <= 0 && this.lowerRightTrapezoidIndex <= 0)
        )
            return _Construct.greaterThan(
                _Construct.segmentAt(this.rightSegmentIndex).getEndPoint(),
                _Construct.segmentAt(this.rightSegmentIndex).getStartPoint(),
            )
                ? 1
                : 0;
        return 0;
    }

    public getLeftSegmentIndex(): number {
        return this.leftSegmentIndex;
    }

    public setLeftSegmentIndex(value: number): void {
        this.leftSegmentIndex = value;
    }

    public getRightSegmentIndex(): number {
        return this.rightSegmentIndex;
    }

    public setRightSegmentIndex(value: number): void {
        this.rightSegmentIndex = value;
    }

    public getUpperPoint(): Vector2Dd {
        return this.upperPoint;
    }

    public getLowerPoint(): Vector2Dd {
        return this.lowerPoint;
    }

    public getUpperLeftTrapezoidIndex(): number {
        return this.upperLeftTrapezoidIndex;
    }

    public setUpperLeftTrapezoidIndex(value: number): void {
        this.upperLeftTrapezoidIndex = value;
    }

    public getUpperRightTrapezoidIndex(): number {
        return this.upperRightTrapezoidIndex;
    }

    public setUpperRightTrapezoidIndex(value: number): void {
        this.upperRightTrapezoidIndex = value;
    }

    public getLowerLeftTrapezoidIndex(): number {
        return this.lowerLeftTrapezoidIndex;
    }

    public setLowerLeftTrapezoidIndex(value: number): void {
        this.lowerLeftTrapezoidIndex = value;
    }

    public getLowerRightTrapezoidIndex(): number {
        return this.lowerRightTrapezoidIndex;
    }

    public setLowerRightTrapezoidIndex(value: number): void {
        this.lowerRightTrapezoidIndex = value;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getSinkNode(): _TriangulationTrapezoidQueryNode | null {
        return this.sinkNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setSinkNode(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.sinkNodeRef = valueRef;
    }

    public getSavedUpperNeighborIndex(): number {
        return this.savedUpperNeighborIndex;
    }

    public setSavedUpperNeighborIndex(value: number): void {
        this.savedUpperNeighborIndex = value;
    }

    public getSavedUpperNeighborSide(): number {
        return this.savedUpperNeighborSide;
    }

    public setSavedUpperNeighborSide(value: number): void {
        this.savedUpperNeighborSide = value;
    }

    public getStatus(): number {
        return this.status;
    }

    public setStatus(value: number): void {
        this.status = value;
    }
}
