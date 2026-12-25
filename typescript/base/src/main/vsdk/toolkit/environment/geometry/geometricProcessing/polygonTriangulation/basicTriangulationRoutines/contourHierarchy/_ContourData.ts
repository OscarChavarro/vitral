import { _IndexedVertex } from "./_IndexedVertex.js";
export class _ContourData {
    private readonly vertices: _IndexedVertex[] = [];
    private readonly childContours: number[] = [];
    private signedArea = 0;
    private parentContour = -1;
    private depth = -1;

    public getVertices(): _IndexedVertex[] {
        return this.vertices;
    }

    public getChildContours(): number[] {
        return this.childContours;
    }

    public getSignedArea(): number {
        return this.signedArea;
    }

    public setSignedArea(value: number): void {
        this.signedArea = value;
    }

    public getParentContour(): number {
        return this.parentContour;
    }

    public setParentContour(value: number): void {
        this.parentContour = value;
    }

    public getDepth(): number {
        return this.depth;
    }

    public setDepth(value: number): void {
        this.depth = value;
    }
}
