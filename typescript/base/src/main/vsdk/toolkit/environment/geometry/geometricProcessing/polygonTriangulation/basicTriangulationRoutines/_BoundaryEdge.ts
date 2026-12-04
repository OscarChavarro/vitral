import { Vector2Dd } from "../../../../../common/linealAlgebra/Vector2Dd.js";

export class _BoundaryEdge {
    public readonly start: Vector2Dd;
    public readonly end: Vector2Dd;

    public constructor(start: Vector2Dd, end: Vector2Dd) {
        this.start = new Vector2Dd(start);
        this.end = new Vector2Dd(end);
    }
}
