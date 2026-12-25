import { MediaEntity } from "../MediaEntity.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { byte, signedByte, unsigned } from "./_pixel.js";
export class RGBPixel extends MediaEntity {
    private r: number;
    private g: number;
    private b: number;
    public constructor(r = 0, g = 0, b = 0) {
        super();
        this.r = signedByte(r);
        this.g = signedByte(g);
        this.b = signedByte(b);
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
    public importFromColorRgb(c: ColorRgb): void {
        this.r = byte(Math.max(0, Math.min(1, c.r())) * 255);
        this.g = byte(Math.max(0, Math.min(1, c.g())) * 255);
        this.b = byte(Math.max(0, Math.min(1, c.b())) * 255);
    }
    public isBlack(): boolean {
        return this.r === 0 && this.g === 0 && this.b === 0;
    }
    public override toString(): string {
        return `<${unsigned(this.r)}, ${unsigned(this.g)}, ${unsigned(this.b)}>`;
    }
}
