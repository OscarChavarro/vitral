import { Vector2Dd } from "../../../../../../common/linealAlgebra/Vector2Dd.js";
import { _PlanarPredicates } from "./_PlanarPredicates.js";

/** Segment of the plane, oriented from its source to its target. */
export class _PlanarSegment {
    public readonly source: Vector2Dd;
    public readonly target: Vector2Dd;

    public constructor(sourcePoint: Vector2Dd, targetPoint: Vector2Dd) {
        this.source = new Vector2Dd(sourcePoint);
        this.target = new Vector2Dd(targetPoint);
    }

    /** The orientation matters. */
    public equals(other: _PlanarSegment): boolean {
        return (
            _PlanarPredicates.compareXY(this.source, other.source) === 0 &&
            _PlanarPredicates.compareXY(this.target, other.target) === 0
        );
    }
}
