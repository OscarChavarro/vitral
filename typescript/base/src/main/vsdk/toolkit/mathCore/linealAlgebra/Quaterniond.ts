import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { NullPointerException } from "../../../../java/lang/NullPointerException.js";
import { FundamentalEntity } from "../../common/FundamentalEntity.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "./Vector3Dd.js";
export class Quaterniond extends FundamentalEntity {
    private readonly dv: Vector3Dd;
    private readonly mv: number;
    public constructor();
    public constructor(d: Vector3Dd, m: number);
    public constructor(o: Quaterniond);
    public constructor(a: Vector3Dd | Quaterniond = new Vector3Dd(), m = 0) {
        super();
        if (a instanceof Quaterniond) {
            this.dv = Vector3Dd.copyOf(a.dv);
            this.mv = a.mv;
        } else {
            if (a === null) throw new NullPointerException("Quaterniond direction cannot be null");
            this.dv = Vector3Dd.copyOf(a);
            this.mv = m;
        }
    }
    public static copyOf(o: Quaterniond): Quaterniond {
        if (o === null) throw new NullPointerException("Quaterniond to copy cannot be null");
        return new Quaterniond(o);
    }
    /**
    The turn of `angle` radians around the axis, which can have any length. It
    is the one that changes nothing when the length of the axis is less than
    VSDK.EPSILON (Matrix4x4d does the same only when that length is 0)
    */
    public static axisRotation(angle: number, axis: Vector3Dd): Quaterniond {
        const norm = axis.length();
        if (norm < VSDK.EPSILON) return new Quaterniond(new Vector3Dd(), 1);
        const half = 0.5 * angle;
        return new Quaterniond(axis.multiply(Math.sin(half) / norm), Math.cos(half));
    }
    /**
    The turns of Matrix4x4d.eulerAnglesRotation, in radians: first roll around
    x, then pitch, which raises the x axis to z, and last yaw around z
    */
    public static eulerAnglesRotation(yaw: number, pitch: number, roll: number): Quaterniond {
        // The product of the three turns, without its terms that are zero
        const sinYaw = Math.sin(0.5 * yaw);
        const cosYaw = Math.cos(0.5 * yaw);
        const sinPitch = Math.sin(0.5 * pitch);
        const cosPitch = Math.cos(0.5 * pitch);
        const sinRoll = Math.sin(0.5 * roll);
        const cosRoll = Math.cos(0.5 * roll);
        return new Quaterniond(
            new Vector3Dd(
                sinRoll * cosPitch * cosYaw + cosRoll * sinPitch * sinYaw,
                sinRoll * cosPitch * sinYaw - cosRoll * sinPitch * cosYaw,
                cosRoll * cosPitch * sinYaw + sinRoll * sinPitch * cosYaw,
            ),
            cosRoll * cosPitch * cosYaw - sinRoll * sinPitch * sinYaw,
        );
    }
    public lengthSquared(): number {
        return this.mv * this.mv + this.dv.dotProduct(this.dv);
    }
    public length(): number {
        return Math.sqrt(this.lengthSquared());
    }
    public normalized(): Quaterniond {
        const l = this.length();
        return Math.abs(l) < VSDK.EPSILON ? this : new Quaterniond(this.dv.multiply(1 / l), this.mv * (1 / l));
    }
    public conjugated(): Quaterniond {
        return new Quaterniond(this.dv.multiply(-1), this.mv);
    }
    /**
    The composition this(other(v)): the turn of other is the first one. It
    works on the components, so it makes only the vector and the quaternion of
    the result
    */
    public multiply(other: Quaterniond): Quaterniond {
        const x = this.dv.x();
        const y = this.dv.y();
        const z = this.dv.z();
        const m = this.mv;
        const ox = other.dv.x();
        const oy = other.dv.y();
        const oz = other.dv.z();
        const om = other.mv;
        return new Quaterniond(
            new Vector3Dd(
                m * ox + om * x + (y * oz - z * oy),
                m * oy + om * y + (z * ox - x * oz),
                m * oz + om * z + (x * oy - y * ox),
            ),
            m * om - (x * ox + y * oy + z * oz),
        );
    }
    /**
    The vector after the turn, when the length of this quaternion is 1
    */
    public rotate(v: Vector3Dd): Vector3Dd {
        if (v === null) throw new NullPointerException("Vector to rotate cannot be null");
        const uv = this.dv.crossProduct(v);
        return v.add(uv.multiply(2 * this.mv)).add(this.dv.crossProduct(uv).multiply(2));
    }
    public withDirection(d: Vector3Dd): Quaterniond {
        return new Quaterniond(d, this.mv);
    }
    public withMagnitude(m: number): Quaterniond {
        return new Quaterniond(this.dv, m);
    }
    public direction(): Vector3Dd {
        return this.dv;
    }
    public magnitude(): number {
        return this.mv;
    }
    public epsilonEquals(o: Quaterniond | null, e = VSDK.EPSILON): boolean {
        if (o === null) return false;
        if (e < 0) throw new IllegalArgumentException("epsilon must be >= 0");
        return this.dv.epsilonEquals(o.dv, e) && Math.abs(this.mv - o.mv) <= e;
    }
    public override toString(): string {
        return `${this.dv.toString()} / ${VSDK.formatDouble(this.mv)}`;
    }
}
