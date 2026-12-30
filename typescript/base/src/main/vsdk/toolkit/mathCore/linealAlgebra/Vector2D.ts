export class Vector2D {
    private xv: number;
    private yv: number;

    public constructor(x = 0.0, y = 0.0) {
        this.xv = x;
        this.yv = y;
    }

    public static difference(a: Vector2D, b: Vector2D, o: Vector2D): void {
        o.xv = a.xv - b.xv;
        o.yv = a.yv - b.yv;
    }

    public static norm2(d: Vector2D): number {
        return d.xv * d.xv + d.yv * d.yv;
    }

    public toString(): string {
        return `Vector2D{x=${this.xv}, y=${this.yv}}`;
    }

    public x(): number {
        return this.xv;
    }

    public y(): number {
        return this.yv;
    }
}
