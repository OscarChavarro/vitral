import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";
import type { _PlanarNumber } from "./_PlanarNumber.js";

/** Coordinates of a point, or of the vector between two points. */
export class _Coordinates<N extends _PlanarNumber<N>> {
    private readonly x: N;
    private readonly y: N;

    private constructor(x: N, y: N) {
        this.x = x;
        this.y = y;
    }

    public getX(): N {
        return this.x;
    }

    public getY(): N {
        return this.y;
    }

    public static ofPoint<N extends _PlanarNumber<N>>(
        numberOf: (value: number) => N,
        point: Vector2Dd,
    ): _Coordinates<N> {
        return new _Coordinates<N>(numberOf(point.x()), numberOf(point.y()));
    }

    public static between<N extends _PlanarNumber<N>>(from: _Coordinates<N>, to: _Coordinates<N>): _Coordinates<N> {
        return new _Coordinates<N>(to.x.subtract(from.x), to.y.subtract(from.y));
    }
}
