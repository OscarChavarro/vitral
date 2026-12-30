import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";

export class _BoundaryEdge {
    private readonly start: Vector2Dd;
    private readonly end: Vector2Dd;

    public constructor(start: Vector2Dd, end: Vector2Dd) {
        this.start = new Vector2Dd(start);
        this.end = new Vector2Dd(end);
    }

    public getStart(): Vector2Dd {
        return this.start;
    }

    public getEnd(): Vector2Dd {
        return this.end;
    }
}
