import { Math } from "../../../../../../../../java/lang/Math.js";
import type { Vector2Dd } from "../../../../../../mathCore/linealAlgebra/Vector2Dd.js";

/** Closed rectangle with its sides parallel to the axes. */
export class _PlanarBox {
    private xMin: number;
    private yMin: number;
    private xMax: number;
    private yMax: number;

    public constructor(point: Vector2Dd) {
        this.xMin = point.x();
        this.yMin = point.y();
        this.xMax = point.x();
        this.yMax = point.y();
    }

    private static advance(value: number, steps: number): number {
        const direction = steps > 0 ? Number.POSITIVE_INFINITY : Number.NEGATIVE_INFINITY;
        for (let i = Math.abs(steps); i > 0; --i) {
            value = Math.nextAfter(value, direction);
        }
        return value;
    }

    public include(point: Vector2Dd): void {
        this.xMin = Math.min(this.xMin, point.x());
        this.yMin = Math.min(this.yMin, point.y());
        this.xMax = Math.max(this.xMax, point.x());
        this.yMax = Math.max(this.yMax, point.y());
    }

    /** Moves each side outwards by the given number of representable numbers. */
    public dilate(steps: number): void {
        this.xMin = _PlanarBox.advance(this.xMin, -steps);
        this.yMin = _PlanarBox.advance(this.yMin, -steps);
        this.xMax = _PlanarBox.advance(this.xMax, steps);
        this.yMax = _PlanarBox.advance(this.yMax, steps);
    }

    public contains(point: Vector2Dd): boolean {
        return this.xMin <= point.x() && point.x() <= this.xMax && this.yMin <= point.y() && point.y() <= this.yMax;
    }

    /**
    Whether the maximum of each coordinate is at most the given number of
    representable numbers above the minimum.
    */
    public isWithin(steps: number): boolean {
        return this.xMax <= _PlanarBox.advance(this.xMin, steps) && this.yMax <= _PlanarBox.advance(this.yMin, steps);
    }

    public getXMin(): number {
        return this.xMin;
    }

    public getYMin(): number {
        return this.yMin;
    }

    public getXMax(): number {
        return this.xMax;
    }

    public getYMax(): number {
        return this.yMax;
    }
}
