export class RGBAPixelHDR {
    private r: number;
    private g: number;
    private b: number;
    private a: number;
    public constructor(r = 0, g = 0, b = 0, a = 0) {
        this.r = r;
        this.g = g;
        this.b = b;
        this.a = a;
    }
    public setR(v: number): void {
        this.r = v;
    }
    public getR(): number {
        return this.r;
    }
    public setG(v: number): void {
        this.g = v;
    }
    public getG(): number {
        return this.g;
    }
    public setB(v: number): void {
        this.b = v;
    }
    public getB(): number {
        return this.b;
    }
    public setA(v: number): void {
        this.a = v;
    }
    public getA(): number {
        return this.a;
    }
}
