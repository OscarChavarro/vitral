import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Df } from "./Vector3Df.js";
import { Quaterniond } from "./Quaterniond.js";
const f = Math.fround;
export class Quaternionf extends FundamentalEntity {
    private readonly dv: Vector3Df;
    private readonly mv: number;
    public constructor();
    public constructor(d: Vector3Df, m: number);
    public constructor(o: Quaternionf | Quaterniond);
    public constructor(a: Vector3Df | Quaternionf | Quaterniond = new Vector3Df(), m = 0) {
        super();
        if (a instanceof Quaternionf) {
            this.dv = new Vector3Df(a.dv);
            this.mv = a.mv;
        } else if (a instanceof Quaterniond) {
            this.dv = new Vector3Df(a.direction());
            this.mv = f(a.magnitude());
        } else {
            if (a === null) throw new NullPointerException("Quaternion direction cannot be null");
            this.dv = new Vector3Df(a);
            this.mv = f(m);
        }
    }
    public static copyOf(o: Quaternionf): Quaternionf {
        if (o === null) throw new NullPointerException("Quaternion to copy cannot be null");
        return new Quaternionf(o);
    }
    /**
    The turn of `angle` radians around the axis, which can have any length. It
    is the one that changes nothing when the length of the axis is less than
    VSDK.EPSILON, as in Matrix4x4f
    */
    public static axisRotation(angle: number, axis: Vector3Df): Quaternionf {
        const norm = axis.length();
        if (norm < f(VSDK.EPSILON)) return new Quaternionf(new Vector3Df(), 1);
        const half = f(0.5 * f(angle));
        return new Quaternionf(axis.multiply(f(f(Math.sin(half)) / norm)), f(Math.cos(half)));
    }
    /**
    The turns of Matrix4x4f.eulerAnglesRotation, in radians: first roll around
    x, then pitch, which raises the x axis to z, and last yaw around z
    */
    public static eulerAnglesRotation(yaw: number, pitch: number, roll: number): Quaternionf {
        // The product of the three turns, without its terms that are zero
        const halfYaw = f(0.5 * f(yaw));
        const halfPitch = f(0.5 * f(pitch));
        const halfRoll = f(0.5 * f(roll));
        const sinYaw = f(Math.sin(halfYaw));
        const cosYaw = f(Math.cos(halfYaw));
        const sinPitch = f(Math.sin(halfPitch));
        const cosPitch = f(Math.cos(halfPitch));
        const sinRoll = f(Math.sin(halfRoll));
        const cosRoll = f(Math.cos(halfRoll));
        return new Quaternionf(
            new Vector3Df(
                f(f(f(sinRoll * cosPitch) * cosYaw) + f(f(cosRoll * sinPitch) * sinYaw)),
                f(f(f(sinRoll * cosPitch) * sinYaw) - f(f(cosRoll * sinPitch) * cosYaw)),
                f(f(f(cosRoll * cosPitch) * sinYaw) + f(f(sinRoll * sinPitch) * cosYaw)),
            ),
            f(f(f(cosRoll * cosPitch) * cosYaw) - f(f(sinRoll * sinPitch) * sinYaw)),
        );
    }
    public lengthSquared(): number {
        return f(f(this.mv * this.mv) + this.dv.dotProduct(this.dv));
    }
    public length(): number {
        return f(Math.sqrt(this.lengthSquared()));
    }
    public normalized(): Quaternionf {
        const l = this.length();
        if (Math.abs(l) < f(VSDK.EPSILON)) return this;
        const inverse = f(1 / l);
        return new Quaternionf(this.dv.multiply(inverse), f(this.mv * inverse));
    }
    public conjugated(): Quaternionf {
        return new Quaternionf(this.dv.multiply(-1), this.mv);
    }
    /**
    The composition this(other(v)): the turn of other is the first one. It
    works on the components, so it makes only the vector and the quaternion of
    the result
    */
    public multiply(other: Quaternionf): Quaternionf {
        const x = this.dv.x();
        const y = this.dv.y();
        const z = this.dv.z();
        const m = this.mv;
        const ox = other.dv.x();
        const oy = other.dv.y();
        const oz = other.dv.z();
        const om = other.mv;
        return new Quaternionf(
            new Vector3Df(
                f(f(f(m * ox) + f(om * x)) + f(f(y * oz) - f(z * oy))),
                f(f(f(m * oy) + f(om * y)) + f(f(z * ox) - f(x * oz))),
                f(f(f(m * oz) + f(om * z)) + f(f(x * oy) - f(y * ox))),
            ),
            f(f(m * om) - f(f(f(x * ox) + f(y * oy)) + f(z * oz))),
        );
    }
    /**
    The vector after the turn, when the length of this quaternion is 1
    */
    public rotate(v: Vector3Df): Vector3Df {
        if (v === null) throw new NullPointerException("Vector to rotate cannot be null");
        const uv = this.dv.crossProduct(v);
        return v.add(uv.multiply(f(2 * this.mv))).add(this.dv.crossProduct(uv).multiply(2));
    }
    public withDirection(d: Vector3Df): Quaternionf {
        return new Quaternionf(d, this.mv);
    }
    public withMagnitude(m: number): Quaternionf {
        return new Quaternionf(this.dv, m);
    }
    public direction(): Vector3Df {
        return this.dv;
    }
    public magnitude(): number {
        return this.mv;
    }
    public epsilonEquals(o: Quaternionf | null, e = f(VSDK.EPSILON)): boolean {
        if (o === null) return false;
        e = f(e);
        if (e < 0) throw new IllegalArgumentException("epsilon must be >= 0");
        return this.dv.epsilonEquals(o.dv, e) && Math.abs(f(this.mv - o.mv)) <= e;
    }
    public override toString(): string {
        return `${this.dv.toString()} / ${VSDK.formatDouble(this.mv)}`;
    }
}
