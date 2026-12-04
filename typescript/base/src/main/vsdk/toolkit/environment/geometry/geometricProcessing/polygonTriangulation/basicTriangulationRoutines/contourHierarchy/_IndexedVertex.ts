/**
Vertex of a contour, with its position in the input polygon (all the contours
concatenated, from 0).
*/
export class _IndexedVertex {
    public constructor(
        public readonly x: number,
        public readonly y: number,
        public readonly originalIndex: number,
    ) {}
}
