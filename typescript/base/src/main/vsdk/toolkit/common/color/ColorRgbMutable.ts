import { PrintStream } from "../../../../java/io/PrintStream.js";
import { ColorRgb } from "./ColorRgb.js";
import { VSDK } from "../VSDK.js";

export class ColorRgbMutable {
    /**
    Argument of the constructor for subclasses that keep the components
    elsewhere (ColorRgbCell): the constructor then sets nothing
    */
    public static readonly NO_COMPONENTS: unique symbol = Symbol("ColorRgbMutable.NO_COMPONENTS");

    // Declared, not defined: the constructor creates them on plain instances
    // (in the same order as before), and a subclass can provide them as
    // accessors on its prototype (ColorRgbCell), which an own property would hide
    declare protected red: number;
    declare protected green: number;
    declare protected blue: number;

    public constructor();
    public constructor(inR?: number, inG?: number, inB?: number);
    public constructor(c: ColorRgbMutable | ColorRgb);
    public constructor(noComponents: typeof ColorRgbMutable.NO_COMPONENTS);
    public constructor(
        inR: number | ColorRgbMutable | ColorRgb | typeof ColorRgbMutable.NO_COMPONENTS = 0.0,
        inG = 0.0,
        inB = 0.0,
    ) {
        if (typeof inR === "number") {
            this.red = inR;
            this.green = inG;
            this.blue = inB;
        } else if (inR instanceof ColorRgbMutable) {
            this.red = inR.red;
            this.green = inR.green;
            this.blue = inR.blue;
        } else if (inR !== ColorRgbMutable.NO_COMPONENTS) {
            this.red = inR.getR();
            this.green = inR.getG();
            this.blue = inR.getB();
        }
    }

    public getRed(): number {
        return this.red;
    }

    public getGreen(): number {
        return this.green;
    }

    public getBlue(): number {
        return this.blue;
    }

    public clear(): void {
        this.red = 0.0;
        this.green = 0.0;
        this.blue = 0.0;
    }

    public set(v1: number, v2: number, v3: number): void {
        this.red = v1;
        this.green = v2;
        this.blue = v3;
    }

    public setMonochrome(v: number): void {
        this.red = v;
        this.green = v;
        this.blue = v;
    }

    public isBlack(): boolean {
        return (
            this.red > -VSDK.EPSILON &&
            this.red < VSDK.EPSILON &&
            this.green > -VSDK.EPSILON &&
            this.green < VSDK.EPSILON &&
            this.blue > -VSDK.EPSILON &&
            this.blue < VSDK.EPSILON
        );
    }

    public scaledCopy(a: number, c: ColorRgbMutable): void {
        this.red = a * c.red;
        this.green = a * c.green;
        this.blue = a * c.blue;
    }

    public scale(a: number): void {
        this.red *= a;
        this.green *= a;
        this.blue *= a;
    }

    public scalarProduct(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = s.red * t.red;
        this.green = s.green * t.green;
        this.blue = s.blue * t.blue;
    }

    public selfScalarProduct(s: ColorRgbMutable): void {
        this.red *= s.red;
        this.green *= s.green;
        this.blue *= s.blue;
    }

    public scalarProductScaled(s: ColorRgbMutable, a: number, t: ColorRgbMutable): void {
        this.red = s.red * a * t.red;
        this.green = s.green * a * t.green;
        this.blue = s.blue * a * t.blue;
    }

    public add(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = s.red + t.red;
        this.green = s.green + t.green;
        this.blue = s.blue + t.blue;
    }

    public addScaled(s: ColorRgbMutable, a: number, t: ColorRgbMutable): void {
        this.red = s.red + a * t.red;
        this.green = s.green + a * t.green;
        this.blue = s.blue + a * t.blue;
    }

    public addConstant(s: ColorRgbMutable, a: number): void {
        this.red = s.red + a;
        this.green = s.green + a;
        this.blue = s.blue + a;
    }

    public subtract(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = s.red - t.red;
        this.green = s.green - t.green;
        this.blue = s.blue - t.blue;
    }

    public divide(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = t.red !== 0.0 ? s.red / t.red : s.red;
        this.green = t.green !== 0.0 ? s.green / t.green : s.green;
        this.blue = t.blue !== 0.0 ? s.blue / t.blue : s.blue;
    }

    public scaleInverse(scale: number, s: ColorRgbMutable): void {
        const a = scale !== 0.0 ? 1.0 / scale : 1.0;
        this.red = a * s.red;
        this.green = a * s.green;
        this.blue = a * s.blue;
    }

    public maximumComponent(): number {
        if (this.red > this.green) {
            return this.red > this.blue ? this.red : this.blue;
        }
        return this.green > this.blue ? this.green : this.blue;
    }

    public sumAbsComponents(): number {
        return globalThis.Math.abs(this.red) + globalThis.Math.abs(this.green) + globalThis.Math.abs(this.blue);
    }

    public abs(): void {
        this.red = globalThis.Math.abs(this.red);
        this.green = globalThis.Math.abs(this.green);
        this.blue = globalThis.Math.abs(this.blue);
    }

    public maximum(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = s.red > t.red ? s.red : t.red;
        this.green = s.green > t.green ? s.green : t.green;
        this.blue = s.blue > t.blue ? s.blue : t.blue;
    }

    public minimum(s: ColorRgbMutable, t: ColorRgbMutable): void {
        this.red = s.red < t.red ? s.red : t.red;
        this.green = s.green < t.green ? s.green : t.green;
        this.blue = s.blue < t.blue ? s.blue : t.blue;
    }

    public average(): number {
        return (this.red + this.green + this.blue) / 3.0;
    }

    public interpolateBarycentric(
        c0: ColorRgbMutable,
        c1: ColorRgbMutable,
        c2: ColorRgbMutable,
        u: number,
        v: number,
    ): void {
        this.red = c0.red + u * (c1.red - c0.red) + v * (c2.red - c0.red);
        this.green = c0.green + u * (c1.green - c0.green) + v * (c2.green - c0.green);
        this.blue = c0.blue + u * (c1.blue - c0.blue) + v * (c2.blue - c0.blue);
    }

    public interpolateBiLinear(
        c0: ColorRgbMutable,
        c1: ColorRgbMutable,
        c2: ColorRgbMutable,
        c3: ColorRgbMutable,
        u: number,
        v: number,
    ): void {
        const c = u * v;
        const bb = u - c;
        const d = v - c;

        this.red = c0.red + bb * (c1.red - c0.red) + c * (c2.red - c0.red) + d * (c3.red - c0.red);
        this.green = c0.green + bb * (c1.green - c0.green) + c * (c2.green - c0.green) + d * (c3.green - c0.green);
        this.blue = c0.blue + bb * (c1.blue - c0.blue) + c * (c2.blue - c0.blue) + d * (c3.blue - c0.blue);
    }

    public clip(): void {
        if (this.red < 0.0) {
            this.red = 0.0;
        } else if (this.red > 1.0) {
            this.red = 1.0;
        }

        if (this.green < 0.0) {
            this.green = 0.0;
        } else if (this.green > 1.0) {
            this.green = 1.0;
        }

        if (this.blue < 0.0) {
            this.blue = 0.0;
        } else if (this.blue > 1.0) {
            this.blue = 1.0;
        }
    }

    public print(stream: PrintStream | null): void {
        if (stream === null) {
            return;
        }
        stream.printf("%g %g %g", this.red, this.green, this.blue);
    }

    public toString(): string {
        return `ColorRgbMutable{r=${this.red}, g=${this.green}, b=${this.blue}}`;
    }

    public toImmutable(): ColorRgb {
        return new ColorRgb(this.red, this.green, this.blue);
    }

    /**
    Copies the components of an immutable colour, such as the ones the VITRAL
    tone maps return
    */
    public setFromImmutable(c: ColorRgb): void {
        this.red = c.getR();
        this.green = c.getG();
        this.blue = c.getB();
    }

    public setRed(value: number): void {
        this.red = value;
    }

    public setGreen(value: number): void {
        this.green = value;
    }

    public setBlue(value: number): void {
        this.blue = value;
    }
}
