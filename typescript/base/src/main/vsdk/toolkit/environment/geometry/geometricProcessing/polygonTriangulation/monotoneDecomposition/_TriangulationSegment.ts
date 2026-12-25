import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";
import type { _TriangulationTrapezoidQueryNode } from "./_TriangulationTrapezoidQueryNode.js";
export class _TriangulationSegment {
    private startPoint = new Vector2Dd();
    private endPoint = new Vector2Dd();
    private inserted = false;
    private startPointQueryNode: _TriangulationTrapezoidQueryNode | null = null;
    private endPointQueryNode: _TriangulationTrapezoidQueryNode | null = null;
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

    public getStartPointQueryNode(): _TriangulationTrapezoidQueryNode | null {
        return this.startPointQueryNode;
    }

    public setStartPointQueryNode(value: _TriangulationTrapezoidQueryNode | null): void {
        this.startPointQueryNode = value;
    }

    public getEndPointQueryNode(): _TriangulationTrapezoidQueryNode | null {
        return this.endPointQueryNode;
    }

    public setEndPointQueryNode(value: _TriangulationTrapezoidQueryNode | null): void {
        this.endPointQueryNode = value;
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
