import { Vector2Di } from "./Vector2Di.js";

/**
An axis aligned rectangle of the plane with integer corners: the points
whose coordinates are between those of `minimum` and those of `maximum`,
both included.

As `Vector2Di`, the class does not know the unit of the coordinates. It does
not check that the minimum is below the maximum: a rectangle read from a file
is kept as it was written.
*/
export class Bounds2Di {
    private readonly minimum: Vector2Di;
    private readonly maximum: Vector2Di;

    public constructor(minimumCorner: Vector2Di = new Vector2Di(), maximumCorner: Vector2Di = new Vector2Di()) {
        this.minimum = minimumCorner;
        this.maximum = maximumCorner;
    }

    public getMinimum(): Vector2Di {
        return this.minimum;
    }

    public getMaximum(): Vector2Di {
        return this.maximum;
    }

    public getWidth(): number {
        return (this.maximum.x() - this.minimum.x()) | 0;
    }

    public getHeight(): number {
        return (this.maximum.y() - this.minimum.y()) | 0;
    }

    public contains(point: Vector2Di): boolean {
        return (
            point.x() >= this.minimum.x() &&
            point.x() <= this.maximum.x() &&
            point.y() >= this.minimum.y() &&
            point.y() <= this.maximum.y()
        );
    }

    public equals(other: Bounds2Di): boolean {
        return this.minimum.equals(other.minimum) && this.maximum.equals(other.maximum);
    }

    public hashCode(): number {
        return (Math.imul(31, this.minimum.hashCode()) + this.maximum.hashCode()) | 0;
    }

    public toString(): string {
        return (
            "[<" +
            String(this.minimum.x()) +
            ", " +
            String(this.minimum.y()) +
            ">, <" +
            String(this.maximum.x()) +
            ", " +
            String(this.maximum.y()) +
            ">]"
        );
    }
}
