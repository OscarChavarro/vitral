/**
Vertex of a contour, with its position in the input polygon (all the contours
concatenated, from 0).
*/
export class _IndexedVertex {
    public constructor(
        private readonly x: number,
        private readonly y: number,
        private readonly originalIndex: number,
    ) {}

    public getX(): number {
        return this.x;
    }

    public getY(): number {
        return this.y;
    }

    public getOriginalIndex(): number {
        return this.originalIndex;
    }
}
