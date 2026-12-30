import { Double } from "../../../../java/lang/Double.js";
import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { Vector3Dd } from "./Vector3Dd.js";
import { MatrixSingularException } from "./exceptions/MatrixSingularException.js";
import { checkArrayIndex } from "../../media/image/_pixel.js";
/**
Double precision 3x3 matrix M, applied to vectors as columns, v' = M v:

|x'|   |m00  m01  m02|   |x|
|y'| = |m10  m11  m12| * |y|
|z'|   |m20  m21  m22|   |z|

It is a linear map alone: it has no translation, and no scale factor apart
from its values. Immutable; rows and columns are counted from 0
*/
export class Matrix3x3d extends FundamentalEntity {
    private static readonly SINGULARITY_TOLERANCE = 1e-15;
    private readonly m: number[][];
    /**
    The identity
    */
    public constructor();
    public constructor(
        m00: number,
        m01: number,
        m02: number,
        m10: number,
        m11: number,
        m12: number,
        m20: number,
        m21: number,
        m22: number,
    );
    public constructor(other: Matrix3x3d);
    public constructor(
        a: number | Matrix3x3d = 1.0,
        m01 = 0.0,
        m02 = 0.0,
        m10 = 0.0,
        m11 = 1.0,
        m12 = 0.0,
        m20 = 0.0,
        m21 = 0.0,
        m22 = 1.0,
    ) {
        super();
        if (a instanceof Matrix3x3d) {
            this.m = a.m.map((row) => row.slice());
            return;
        }
        this.m = [
            [a, m01, m02],
            [m10, m11, m12],
            [m20, m21, m22],
        ];
    }

    public static identityMatrix(): Matrix3x3d {
        return new Matrix3x3d();
    }

    public static zeroMatrix(): Matrix3x3d {
        return Matrix3x3d.diagonal(0.0, 0.0, 0.0);
    }

    public static diagonal(x: number, y: number, z: number): Matrix3x3d {
        return new Matrix3x3d(x, 0.0, 0.0, 0.0, y, 0.0, 0.0, 0.0, z);
    }

    public static fromColumns(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd): Matrix3x3d {
        return new Matrix3x3d(a.x(), b.x(), c.x(), a.y(), b.y(), c.y(), a.z(), b.z(), c.z());
    }

    public static fromRows(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd): Matrix3x3d {
        return new Matrix3x3d(a.x(), a.y(), a.z(), b.x(), b.y(), b.z(), c.x(), c.y(), c.z());
    }

    /**
    The skew-symmetric matrix K of v: K w is the cross product of v and w
    */
    public static crossProductMatrix(v: Vector3Dd): Matrix3x3d {
        return new Matrix3x3d(0.0, -v.z(), v.y(), v.z(), 0.0, -v.x(), -v.y(), v.x(), 0.0);
    }

    /**
    The symmetric matrix v v^T: applied to w it gives v scaled by the dot
    product of v and w
    */
    public static outerProduct(v: Vector3Dd): Matrix3x3d {
        const xy = v.x() * v.y();
        const xz = v.x() * v.z();
        const yz = v.y() * v.z();
        return new Matrix3x3d(v.x() * v.x(), xy, xz, xy, v.y() * v.y(), yz, xz, yz, v.z() * v.z());
    }

    /**
    The rotation of `angle` radians around the axis, which can have any length
    but 0, by the formula of Rodrigues: R = I + sin(angle) K + (1 - cos(angle)) K^2,
    where K is the cross product matrix of the normalized axis
    */
    public static axisRotation(angle: number, axis: Vector3Dd): Matrix3x3d {
        const v = axis.normalizedFast();
        const a = v.x();
        const b = v.y();
        const c = v.z();
        const cosine = Math.cos(angle);
        const sine = Math.sin(angle);
        const t = 1.0 - cosine;
        const a2 = a * a;
        const b2 = b * b;
        const c2 = c * c;
        const ab = a * b;
        const ac = a * c;
        const bc = b * c;

        return new Matrix3x3d(
            1.0 + t * -(b2 + c2),
            t * ab - sine * c,
            t * ac + sine * b,
            t * ab + sine * c,
            1.0 + t * -(a2 + c2),
            t * bc - sine * a,
            t * ac - sine * b,
            t * bc + sine * a,
            1.0 + t * -(a2 + b2),
        );
    }

    public get(row: number, col: number): number {
        checkArrayIndex(row, 3);
        checkArrayIndex(col, 3);
        return this.m[row]![col]!;
    }

    public withVal(row: number, col: number, val: number): Matrix3x3d {
        checkArrayIndex(row, 3);
        checkArrayIndex(col, 3);
        const r = new Matrix3x3d(this);
        r.m[row]![col] = val;
        return r;
    }

    public getColumn(col: number): Vector3Dd {
        checkArrayIndex(col, 3);
        return new Vector3Dd(this.m[0]![col]!, this.m[1]![col]!, this.m[2]![col]!);
    }

    public getRow(row: number): Vector3Dd {
        checkArrayIndex(row, 3);
        return new Vector3Dd(this.m[row]![0]!, this.m[row]![1]!, this.m[row]![2]!);
    }

    public add(other: Matrix3x3d): Matrix3x3d {
        return new Matrix3x3d(
            this.m[0]![0]! + other.m[0]![0]!,
            this.m[0]![1]! + other.m[0]![1]!,
            this.m[0]![2]! + other.m[0]![2]!,
            this.m[1]![0]! + other.m[1]![0]!,
            this.m[1]![1]! + other.m[1]![1]!,
            this.m[1]![2]! + other.m[1]![2]!,
            this.m[2]![0]! + other.m[2]![0]!,
            this.m[2]![1]! + other.m[2]![1]!,
            this.m[2]![2]! + other.m[2]![2]!,
        );
    }

    public subtract(other: Matrix3x3d): Matrix3x3d {
        return new Matrix3x3d(
            this.m[0]![0]! - other.m[0]![0]!,
            this.m[0]![1]! - other.m[0]![1]!,
            this.m[0]![2]! - other.m[0]![2]!,
            this.m[1]![0]! - other.m[1]![0]!,
            this.m[1]![1]! - other.m[1]![1]!,
            this.m[1]![2]! - other.m[1]![2]!,
            this.m[2]![0]! - other.m[2]![0]!,
            this.m[2]![1]! - other.m[2]![1]!,
            this.m[2]![2]! - other.m[2]![2]!,
        );
    }

    public multiply(a: number): Matrix3x3d;
    /**
    M v
    */
    public multiply(v: Vector3Dd): Vector3Dd;
    /**
    The composition this(other(v))
    */
    public multiply(other: Matrix3x3d): Matrix3x3d;
    public multiply(o: number | Vector3Dd | Matrix3x3d): Matrix3x3d | Vector3Dd {
        if (o instanceof Matrix3x3d) return this.multiplyMatrix(o);
        if (o instanceof Vector3Dd) return this.multiplyVector(o);
        return this.multiplyScalar(o);
    }

    private multiplyScalar(a: number): Matrix3x3d {
        return new Matrix3x3d(
            this.m[0]![0]! * a,
            this.m[0]![1]! * a,
            this.m[0]![2]! * a,
            this.m[1]![0]! * a,
            this.m[1]![1]! * a,
            this.m[1]![2]! * a,
            this.m[2]![0]! * a,
            this.m[2]![1]! * a,
            this.m[2]![2]! * a,
        );
    }

    private multiplyVector(v: Vector3Dd): Vector3Dd {
        return new Vector3Dd(
            this.m[0]![0]! * v.x() + this.m[0]![1]! * v.y() + this.m[0]![2]! * v.z(),
            this.m[1]![0]! * v.x() + this.m[1]![1]! * v.y() + this.m[1]![2]! * v.z(),
            this.m[2]![0]! * v.x() + this.m[2]![1]! * v.y() + this.m[2]![2]! * v.z(),
        );
    }

    private multiplyMatrix(other: Matrix3x3d): Matrix3x3d {
        return new Matrix3x3d(
            this.m[0]![0]! * other.m[0]![0]! + this.m[0]![1]! * other.m[1]![0]! + this.m[0]![2]! * other.m[2]![0]!,
            this.m[0]![0]! * other.m[0]![1]! + this.m[0]![1]! * other.m[1]![1]! + this.m[0]![2]! * other.m[2]![1]!,
            this.m[0]![0]! * other.m[0]![2]! + this.m[0]![1]! * other.m[1]![2]! + this.m[0]![2]! * other.m[2]![2]!,
            this.m[1]![0]! * other.m[0]![0]! + this.m[1]![1]! * other.m[1]![0]! + this.m[1]![2]! * other.m[2]![0]!,
            this.m[1]![0]! * other.m[0]![1]! + this.m[1]![1]! * other.m[1]![1]! + this.m[1]![2]! * other.m[2]![1]!,
            this.m[1]![0]! * other.m[0]![2]! + this.m[1]![1]! * other.m[1]![2]! + this.m[1]![2]! * other.m[2]![2]!,
            this.m[2]![0]! * other.m[0]![0]! + this.m[2]![1]! * other.m[1]![0]! + this.m[2]![2]! * other.m[2]![0]!,
            this.m[2]![0]! * other.m[0]![1]! + this.m[2]![1]! * other.m[1]![1]! + this.m[2]![2]! * other.m[2]![1]!,
            this.m[2]![0]! * other.m[0]![2]! + this.m[2]![1]! * other.m[1]![2]! + this.m[2]![2]! * other.m[2]![2]!,
        );
    }

    public transpose(): Matrix3x3d {
        return new Matrix3x3d(
            this.m[0]![0]!,
            this.m[1]![0]!,
            this.m[2]![0]!,
            this.m[0]![1]!,
            this.m[1]![1]!,
            this.m[2]![1]!,
            this.m[0]![2]!,
            this.m[1]![2]!,
            this.m[2]![2]!,
        );
    }

    public determinant(): number {
        return (
            this.m[0]![0]! * (this.m[1]![1]! * this.m[2]![2]! - this.m[2]![1]! * this.m[1]![2]!) -
            this.m[0]![1]! * (this.m[1]![0]! * this.m[2]![2]! - this.m[2]![0]! * this.m[1]![2]!) +
            this.m[0]![2]! * (this.m[1]![0]! * this.m[2]![1]! - this.m[2]![0]! * this.m[1]![1]!)
        );
    }

    /**
    The determinant is compared with its Hadamard bounds (the product of the
    lengths of the rows, and the one of the columns), so the scale of the matrix
    does not matter, as in Matrix4x4d
    */
    public isInvertible(): boolean {
        const rowBound = this.getRow(0).length() * this.getRow(1).length() * this.getRow(2).length();
        const columnBound = this.getColumn(0).length() * this.getColumn(1).length() * this.getColumn(2).length();
        const bound = rowBound < columnBound ? rowBound : columnBound;
        return Math.abs(this.determinant()) > Matrix3x3d.SINGULARITY_TOLERANCE * bound;
    }

    /**
    Throws MatrixSingularException when isInvertible() is false
    */
    public inverse(): Matrix3x3d {
        if (!this.isInvertible()) {
            throw new MatrixSingularException("Trying to invert a matrix with zero determinant");
        }

        // The adjugate matrix, divided by the determinant
        const adjugate = new Matrix3x3d(
            this.m[1]![1]! * this.m[2]![2]! - this.m[1]![2]! * this.m[2]![1]!,
            this.m[0]![2]! * this.m[2]![1]! - this.m[0]![1]! * this.m[2]![2]!,
            this.m[0]![1]! * this.m[1]![2]! - this.m[0]![2]! * this.m[1]![1]!,
            this.m[1]![2]! * this.m[2]![0]! - this.m[1]![0]! * this.m[2]![2]!,
            this.m[0]![0]! * this.m[2]![2]! - this.m[0]![2]! * this.m[2]![0]!,
            this.m[0]![2]! * this.m[1]![0]! - this.m[0]![0]! * this.m[1]![2]!,
            this.m[1]![0]! * this.m[2]![1]! - this.m[1]![1]! * this.m[2]![0]!,
            this.m[0]![1]! * this.m[2]![0]! - this.m[0]![0]! * this.m[2]![1]!,
            this.m[0]![0]! * this.m[1]![1]! - this.m[0]![1]! * this.m[1]![0]!,
        );
        const d =
            this.m[0]![0]! * adjugate.m[0]![0]! +
            this.m[0]![1]! * adjugate.m[1]![0]! +
            this.m[0]![2]! * adjugate.m[2]![0]!;
        return adjugate.multiply(1.0 / d);
    }

    public epsilonEquals(other: Matrix3x3d, epsilon: number): boolean {
        for (let i = 0; i < 3; i++) {
            for (let j = 0; j < 3; j++) {
                if (!(Math.abs(this.m[i]![j]! - other.m[i]![j]!) <= epsilon)) {
                    return false;
                }
            }
        }
        return true;
    }

    public equals(other: unknown): boolean {
        if (this === other) return true;
        if (!(other instanceof Matrix3x3d)) return false;
        for (let i = 0; i < 3; i++) {
            for (let j = 0; j < 3; j++) {
                if (this.m[i]![j]! !== other.m[i]![j]!) {
                    return false;
                }
            }
        }
        return true;
    }

    public hashCode(): number {
        let result = 0;
        for (let i = 0; i < 3; i++) {
            for (let j = 0; j < 3; j++) {
                result = (Math.imul(31, result) + Double.hashCode(this.m[i]![j]! + 0)) | 0;
            }
        }
        return result;
    }
}
