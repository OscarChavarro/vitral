import { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import { _PlanarPredicates } from "./_PlanarPredicates.js";

/** Triangle of the plane, with its three corners in order. */
export class _PlanarTriangle {
    private readonly corners: readonly [Vector2Dd, Vector2Dd, Vector2Dd];

    public constructor(p: Vector2Dd, q: Vector2Dd, r: Vector2Dd) {
        this.corners = [new Vector2Dd(p), new Vector2Dd(q), new Vector2Dd(r)];
    }

    /** The orientation matters, but not the corner the triangle starts with. */
    public equals(other: _PlanarTriangle): boolean {
        for (let i = 0; i < 3; ++i) {
            if (_PlanarPredicates.compareXY(this.corners[0], other.corners[i]!) === 0) {
                return (
                    _PlanarPredicates.compareXY(this.corners[1], other.corners[(i + 1) % 3]!) === 0 &&
                    _PlanarPredicates.compareXY(this.corners[2], other.corners[(i + 2) % 3]!) === 0
                );
            }
        }
        return false;
    }

    /// BORROW (return): attribute `corners`
    public getCorners(): readonly [Vector2Dd, Vector2Dd, Vector2Dd] {
        return this.corners;
    }
}
