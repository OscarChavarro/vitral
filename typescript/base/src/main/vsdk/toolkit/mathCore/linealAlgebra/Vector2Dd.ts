import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { VSDK } from "../../common/VSDK.js";
import { Double } from "../../../../java/lang/Double.js";
export class Vector2Dd extends FundamentalEntity {
    private xv: number;
    private yv: number;
    public constructor();
    public constructor(x: number, y: number);
    public constructor(o: Vector2Dd);
    public constructor(a: number | Vector2Dd = 0, b = 0) {
        super();
        if (a === null) throw new NullPointerException("Vector2Dd to copy cannot be null");
        if (a instanceof Vector2Dd) {
            this.xv = a.xv;
            this.yv = a.yv;
        } else {
            this.xv = a;
            this.yv = b;
        }
    }
    public static copyOf(o: Vector2Dd): Vector2Dd {
        return new Vector2Dd(o);
    }
    public multiply(a: number): Vector2Dd {
        return new Vector2Dd(a * this.xv, a * this.yv);
    }
    public length(): number {
        return Math.sqrt(this.lengthSquared());
    }
    public static distance(a: Vector2Dd, b: Vector2Dd): number {
        const dx = a.xv - b.xv;
        const dy = a.yv - b.yv;
        return Math.sqrt(dx * dx + dy * dy);
    }
    public add(o: Vector2Dd): Vector2Dd {
        return new Vector2Dd(this.xv + o.xv, this.yv + o.yv);
    }
    public subtract(o: Vector2Dd): Vector2Dd {
        return new Vector2Dd(this.xv - o.xv, this.yv - o.yv);
    }
    /**
    Square of the length (the dot product with itself)
    */
    public lengthSquared(): number {
        return this.xv * this.xv + this.yv * this.yv;
    }
    public set(a: Vector2Dd): void;
    public set(x: number, y: number): void;
    public set(a: number | Vector2Dd, b?: number): void {
        if (a === null) throw new NullPointerException("Vector2Dd to copy cannot be null");
        if (a instanceof Vector2Dd) {
            this.xv = a.xv;
            this.yv = a.yv;
        } else {
            this.xv = a;
            this.yv = b!;
        }
    }
    public withX(x: number): Vector2Dd {
        return new Vector2Dd(x, this.yv);
    }
    public withY(y: number): Vector2Dd {
        return new Vector2Dd(this.xv, y);
    }
    public epsilonEquals(o: Vector2Dd | null, e = VSDK.EPSILON): boolean {
        if (o === null) return false;
        if (e < 0) throw new IllegalArgumentException("epsilon must be >= 0");
        return Math.abs(this.xv - o.xv) <= e && Math.abs(this.yv - o.yv) <= e;
    }
    public equals(other: unknown): boolean {
        return (
            other instanceof Vector2Dd &&
            Double.compare(this.xv, other.xv) === 0 &&
            Double.compare(this.yv, other.yv) === 0
        );
    }
    public hashCode(): number {
        return (Math.imul(31, Double.hashCode(this.xv)) + Double.hashCode(this.yv)) | 0;
    }
    public override toString(): string {
        return `<${VSDK.formatDouble(this.xv)}, ${VSDK.formatDouble(this.yv)}>`;
    }

    public x(): number {
        return this.xv;
    }

    public setX(value: number): void {
        this.xv = value;
    }

    public y(): number {
        return this.yv;
    }

    public setY(value: number): void {
        this.yv = value;
    }
}
