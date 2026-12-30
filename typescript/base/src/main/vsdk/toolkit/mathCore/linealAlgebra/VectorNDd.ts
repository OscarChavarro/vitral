import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { VSDK } from "../../common/VSDK.js";
import { MatrixDimensionMismatchException } from "./exceptions/MatrixDimensionMismatchException.js";
import { MatrixIndexOutOfBoundsException } from "./exceptions/MatrixIndexOutOfBoundsException.js";
import { Double } from "../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";

/**
 * Vector of N components, where N is only known when the program runs: unknowns
 * of a system of equations, a gradient, the parameters of a function. It is the
 * vector of `MatrixNxM`, and it is neither a row nor a column. It is immutable,
 * and its components are counted from 0. When N is 2, 3 or 4, use `Vector2Dd`,
 * `Vector3Dd` or `Vector4Dd`.
 */
export class VectorNDd extends FundamentalEntity {
    private readonly components: Float64Array;
    /** Vector of n components, all of them 0. */
    public constructor(n: number);
    /** Vector with a copy of the n values. */
    public constructor(n: number, values: ArrayLike<number>);
    public constructor(other: VectorNDd);
    public constructor(a: number | VectorNDd, values?: ArrayLike<number>) {
        super();
        if (a === null) throw new NullPointerException("VectorNDd to copy cannot be null");
        if (a instanceof VectorNDd) {
            this.components = a.components;
            return;
        }
        if (!Number.isInteger(a) || a <= 0)
            throw new MatrixDimensionMismatchException("Invalid vector size: number of components must be > 0");
        if (values === null) throw new NullPointerException("Values of the vector cannot be null");
        if (values !== undefined && values.length !== a)
            throw new MatrixDimensionMismatchException("A vector needs as many values as components");
        this.components = values === undefined ? new Float64Array(a) : Float64Array.from(values);
    }
    public static copyOf(other: VectorNDd): VectorNDd {
        return new VectorNDd(other);
    }
    public getNumComponents(): number {
        return this.components.length;
    }
    public getVal(i: number): number {
        this.validatePosition(i);
        return this.components[i]!;
    }
    public withVal(i: number, val: number): VectorNDd {
        this.validatePosition(i);
        return this.map((x, j) => (j === i ? val : x));
    }
    public add(other: VectorNDd): VectorNDd {
        this.validateSameSize(other);
        return this.map((x, i) => x + other.components[i]!);
    }
    public subtract(other: VectorNDd): VectorNDd {
        this.validateSameSize(other);
        return this.map((x, i) => x - other.components[i]!);
    }
    public multiply(a: number): VectorNDd {
        return this.map((x) => a * x);
    }
    public dotProduct(other: VectorNDd): number {
        this.validateSameSize(other);
        let accum = 0;
        for (let i = 0; i < this.components.length; i++) accum += this.components[i]! * other.components[i]!;
        return accum;
    }
    public length(): number {
        return Math.sqrt(this.lengthSquared());
    }
    public lengthSquared(): number {
        return this.dotProduct(this);
    }
    /** @returns this vector with length 1, or the same vector if its length is not greater than VSDK.EPSILON */
    public normalized(): VectorNDd {
        const t = this.lengthSquared();
        return t <= VSDK.EPSILON * VSDK.EPSILON ? this : this.multiply(1 / Math.sqrt(t));
    }
    public epsilonEquals(other: VectorNDd | null, epsilon = VSDK.EPSILON): boolean {
        if (other === null) return false;
        if (epsilon < 0) throw new IllegalArgumentException("epsilon must be >= 0");
        if (this.components.length !== other.components.length) return false;
        for (let i = 0; i < this.components.length; i++) {
            if (Math.abs(this.components[i]! - other.components[i]!) > epsilon) return false;
        }
        return true;
    }
    public equals(other: unknown): boolean {
        return (
            other instanceof VectorNDd &&
            this.components.length === other.components.length &&
            this.components.every((value, i) => Double.compare(value, other.components[i]!) === 0)
        );
    }
    public hashCode(): number {
        let result = 1;
        for (const value of this.components) result = (Math.imul(31, result) + Double.hashCode(value)) | 0;
        return result;
    }
    public override toString(): string {
        return `<${Array.from(this.components, (x) => VSDK.formatDouble(x)).join(", ")}>`;
    }
    private map(operation: (value: number, i: number) => number): VectorNDd {
        return new VectorNDd(this.components.length, this.components.map(operation));
    }
    private validatePosition(i: number): void {
        if (!Number.isInteger(i) || i < 0 || i >= this.components.length)
            throw new MatrixIndexOutOfBoundsException(`Invalid vector position [${i}]`);
    }
    private validateSameSize(other: VectorNDd): void {
        if (this.components.length !== other.components.length)
            throw new MatrixDimensionMismatchException("Both vectors must have the same number of components");
    }
}
