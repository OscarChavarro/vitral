/**
A point or a direction in the plane with integer coordinates.

The class does not know the unit of its coordinates: they can be the units
of a grid, the units of a map or fixed point numbers. The operations only
add, subtract and scale by an integer, in `int` arithmetic, so they give the
same result whatever the unit is.

C++ computes in `int`: TypeScript keeps the results to 32 bits (`| 0` and
`Math.imul`), so they wrap as the C++ ones do.
*/
export class Vector2Di {
    private readonly xv: number;
    private readonly yv: number;

    public constructor(x = 0, y = 0) {
        this.xv = x | 0;
        this.yv = y | 0;
    }

    public x(): number {
        return this.xv;
    }

    public y(): number {
        return this.yv;
    }

    public withX(nx: number): Vector2Di {
        return new Vector2Di(nx, this.yv);
    }

    public withY(ny: number): Vector2Di {
        return new Vector2Di(this.xv, ny);
    }

    public add(b: Vector2Di): Vector2Di {
        return new Vector2Di((this.xv + b.xv) | 0, (this.yv + b.yv) | 0);
    }

    public subtract(b: Vector2Di): Vector2Di {
        return new Vector2Di((this.xv - b.xv) | 0, (this.yv - b.yv) | 0);
    }

    public multiply(a: number): Vector2Di {
        return new Vector2Di(Math.imul(a, this.xv), Math.imul(a, this.yv));
    }

    public equals(other: Vector2Di): boolean {
        return this.xv === other.xv && this.yv === other.yv;
    }

    public hashCode(): number {
        let result = this.xv >>> 0;
        result = (Math.imul(31, result) + (this.yv >>> 0)) >>> 0;
        return result | 0;
    }

    public toString(): string {
        return "<" + String(this.xv) + ", " + String(this.yv) + ">";
    }
}
