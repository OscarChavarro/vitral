import { Vector2Dd } from "../../../../../mathCore/linealAlgebra/Vector2Dd.js";

/**
Part of a constraint segment between two consecutive vertices of the arrangement of the
polygon and its constraints, inside of the polygon or on its boundary.
*/
export class _ConstraintPiece {
    private readonly start: Vector2Dd;
    private readonly end: Vector2Dd;
    private readonly segment: number;
    private readonly onBoundary: boolean;

    public constructor(start: Vector2Dd, end: Vector2Dd, segment: number, onBoundary: boolean) {
        this.start = new Vector2Dd(start);
        this.end = new Vector2Dd(end);
        this.segment = segment;
        this.onBoundary = onBoundary;
    }

    public getStart(): Vector2Dd {
        return this.start;
    }

    public getEnd(): Vector2Dd {
        return this.end;
    }

    /** The lowest of the segments that cover it. */
    public getSegment(): number {
        return this.segment;
    }

    public isOnBoundary(): boolean {
        return this.onBoundary;
    }
}
