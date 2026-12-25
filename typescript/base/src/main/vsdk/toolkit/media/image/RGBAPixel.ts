import { MediaEntity } from "../MediaEntity.js";
import { signedByte, unsigned } from "./_pixel.js";
export class RGBAPixel extends MediaEntity {
    private r: number;
    private g: number;
    private b: number;
    private a: number;
    public constructor(r = 0, g = 0, b = 0, a = 0) {
        super();
        this.r = signedByte(r);
        this.g = signedByte(g);
        this.b = signedByte(b);
        this.a = signedByte(a);
    }
    public setR(v: number): void {
        this.r = signedByte(v);
    }
    public getR(): number {
        return this.r;
    }
    public setG(v: number): void {
        this.g = signedByte(v);
    }
    public getG(): number {
        return this.g;
    }
    public setB(v: number): void {
        this.b = signedByte(v);
    }
    public getB(): number {
        return this.b;
    }
    public setA(v: number): void {
        this.a = signedByte(v);
    }
    public getA(): number {
        return this.a;
    }
    public override toString(): string {
        return `<${unsigned(this.r)}, ${unsigned(this.g)}, ${unsigned(this.b)}, ${unsigned(this.a)}>`;
    }
}
