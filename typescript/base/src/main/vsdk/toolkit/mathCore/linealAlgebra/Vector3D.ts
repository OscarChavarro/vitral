import { CoordinateAxis } from "./CoordinateAxis.js";
import { Numeric } from "./Numeric.js";

export class Vector3D {
    private xv: number;
    private yv: number;
    private zv: number;

    public constructor(a = 0.0, b = 0.0, c = 0.0) {
        this.xv = a;
        this.yv = b;
        this.zv = c;
    }

    public static unitX(): Vector3D {
        return new Vector3D(1.0, 0.0, 0.0);
    }

    public static unitY(): Vector3D {
        return new Vector3D(0.0, 1.0, 0.0);
    }

    public static unitZ(): Vector3D {
        return new Vector3D(0.0, 0.0, 1.0);
    }

    public transform(xAxis: Vector3D, yAxis: Vector3D, zAxis: Vector3D): Vector3D {
        return new Vector3D(xAxis.dotProduct(this), yAxis.dotProduct(this), zAxis.dotProduct(this));
    }

    public tolerance(epsilon: number): number {
        return epsilon * (globalThis.Math.abs(this.xv) + globalThis.Math.abs(this.yv) + globalThis.Math.abs(this.zv));
    }

    public equals(w: Vector3D, epsilon: number): boolean {
        return (
            Numeric.doubleEqual(this.xv, w.xv, epsilon) &&
            Numeric.doubleEqual(this.yv, w.yv, epsilon) &&
            Numeric.doubleEqual(this.zv, w.zv, epsilon)
        );
    }

    public dominantCoordinate(): CoordinateAxis {
        const ax = globalThis.Math.abs(this.xv);
        const ay = globalThis.Math.abs(this.yv);
        const az = globalThis.Math.abs(this.zv);
        const indexValue = globalThis.Math.max(ax, globalThis.Math.max(ay, az));

        if (indexValue === ax) {
            return CoordinateAxis.X;
        }
        return indexValue === ay ? CoordinateAxis.Y : CoordinateAxis.Z;
    }

    public dotProduct(b: Vector3D): number {
        return this.xv * b.xv + this.yv * b.yv + this.zv * b.zv;
    }

    public norm2(): number {
        return this.xv * this.xv + this.yv * this.yv + this.zv * this.zv;
    }

    public norm(): number {
        return globalThis.Math.sqrt(this.norm2());
    }

    public distance(p2: Vector3D): number {
        const d = new Vector3D();
        d.subtraction(p2, this);
        return d.norm();
    }

    public distance2(p2: Vector3D): number {
        const d = new Vector3D();
        d.subtraction(p2, this);
        return d.norm2();
    }

    public set(xParam: number, yParam: number, zParam: number): void {
        this.xv = xParam;
        this.yv = yParam;
        this.zv = zParam;
    }

    public copy(v: Vector3D): void {
        this.xv = v.xv;
        this.yv = v.yv;
        this.zv = v.zv;
    }

    public combine(a: number, v: Vector3D, b: number, w: Vector3D): void {
        this.xv = a * v.xv + b * w.xv;
        this.yv = a * v.yv + b * w.yv;
        this.zv = a * v.zv + b * w.zv;
    }

    public addition(a: Vector3D, b: Vector3D): void {
        this.xv = a.xv + b.xv;
        this.yv = a.yv + b.yv;
        this.zv = a.zv + b.zv;
    }

    public subtraction(a: Vector3D, b: Vector3D): void {
        this.xv = a.xv - b.xv;
        this.yv = a.yv - b.yv;
        this.zv = a.zv - b.zv;
    }

    public sumScaled(a: Vector3D, s: number, b: Vector3D): void {
        this.xv = a.xv + s * b.xv;
        this.yv = a.yv + s * b.yv;
        this.zv = a.zv + s * b.zv;
    }

    public scaledCopy(s: number, v: Vector3D): void {
        this.xv = s * v.xv;
        this.yv = s * v.yv;
        this.zv = s * v.zv;
    }

    public inverseScaledCopy(s: number, v: Vector3D, epsilon: number): void {
        const normalizedFactor = s < -epsilon || s > epsilon ? 1.0 / s : 1.0;
        this.xv = normalizedFactor * v.xv;
        this.yv = normalizedFactor * v.yv;
        this.zv = normalizedFactor * v.zv;
    }

    public normalize(epsilon: number): void {
        const n = this.norm();
        this.inverseScaledCopy(n, this, epsilon);
    }

    public normalized(): Vector3D {
        const out = new Vector3D();
        out.copy(this);
        out.normalize(Numeric.EPSILON_FLOAT);
        return out;
    }

    public crossProduct(a: Vector3D, b: Vector3D): void {
        this.xv = a.yv * b.zv - a.zv * b.yv;
        this.yv = a.zv * b.xv - a.xv * b.zv;
        this.zv = a.xv * b.yv - a.yv * b.xv;
    }

    public combine3(o: Vector3D, a: number, v: Vector3D, b: number, w: Vector3D): void {
        this.xv = o.xv + a * v.xv + b * w.xv;
        this.yv = o.yv + a * v.yv + b * w.yv;
        this.zv = o.zv + a * v.zv + b * w.zv;
    }

    public tripleCrossProduct(v1: Vector3D, v2: Vector3D, v3: Vector3D): void {
        const d1 = new Vector3D();
        const d2 = new Vector3D();
        d1.subtraction(v3, v2);
        d2.subtraction(v1, v2);
        this.crossProduct(d1, d2);
    }

    public midPoint(p1: Vector3D, p2: Vector3D): void {
        this.xv = 0.5 * (p1.xv + p2.xv);
        this.yv = 0.5 * (p1.yv + p2.yv);
        this.zv = 0.5 * (p1.zv + p2.zv);
    }

    public toString(): string {
        return `Vector3D{x=${this.xv}, y=${this.yv}, z=${this.zv}}`;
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

    public z(): number {
        return this.zv;
    }

    public setZ(value: number): void {
        this.zv = value;
    }
}
