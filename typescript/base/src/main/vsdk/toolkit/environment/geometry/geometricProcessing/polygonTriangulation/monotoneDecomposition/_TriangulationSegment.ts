import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _TriangulationTrapezoidQueryNode } from "./_TriangulationTrapezoidQueryNode.js";
export class _TriangulationSegment {
    private startPoint = new Vector2Dd();
    private endPoint = new Vector2Dd();
    private inserted = false;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private startPointQueryNodeRef: _TriangulationTrapezoidQueryNode | null = null;
    /// ARENA: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    private endPointQueryNodeRef: _TriangulationTrapezoidQueryNode | null = null;
    private nextSegmentIndex = 0;
    private previousSegmentIndex = 0;

    public getStartPoint(): Vector2Dd {
        return this.startPoint;
    }

    public getEndPoint(): Vector2Dd {
        return this.endPoint;
    }

    public isInserted(): boolean {
        return this.inserted;
    }

    public setInserted(value: boolean): void {
        this.inserted = value;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getStartPointQueryNode(): _TriangulationTrapezoidQueryNode | null {
        return this.startPointQueryNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setStartPointQueryNode(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.startPointQueryNodeRef = valueRef;
    }

    /// ARENA (return): node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public getEndPointQueryNode(): _TriangulationTrapezoidQueryNode | null {
        return this.endPointQueryNodeRef;
    }

    /// ARENA: `valueRef`: node of `_Construct.queryNodes`; held until `_Construct.resetTrapezoidQueryNodes`
    public setEndPointQueryNode(valueRef: _TriangulationTrapezoidQueryNode | null): void {
        this.endPointQueryNodeRef = valueRef;
    }

    public getNextSegmentIndex(): number {
        return this.nextSegmentIndex;
    }

    public setNextSegmentIndex(value: number): void {
        this.nextSegmentIndex = value;
    }

    public getPreviousSegmentIndex(): number {
        return this.previousSegmentIndex;
    }

    public setPreviousSegmentIndex(value: number): void {
        this.previousSegmentIndex = value;
    }
}
