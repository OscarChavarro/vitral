import { RGBAPixelHDR } from "./RGBAPixelHDR.js";
import { checkArrayIndex } from "./_pixel.js";
export class RGBAImageHDRUncompressed {
    private xSize = 0;
    private ySize = 0;
    /// OWN: array held until replaced or released with this object
    private data: Uint16Array | null = null;
    public getXSize(): number {
        return this.xSize;
    }
    public getYSize(): number {
        return this.ySize;
    }
    public allocate(w: number, h: number): void {
        this.xSize = w;
        this.ySize = h;
        this.data = new Uint16Array(w * h * 4);
    }
    /// BORROW: `pRef`: valid during the call
    public getPixel(x: number, y: number, pRef: RGBAPixelHDR): void {
        const i = (y * this.xSize + x) * 4,
            d = this.data!;
        checkArrayIndex(i, d.length);
        pRef.setR(d[i]!);
        checkArrayIndex(i + 1, d.length);
        pRef.setG(d[i + 1]!);
        checkArrayIndex(i + 2, d.length);
        pRef.setB(d[i + 2]!);
        checkArrayIndex(i + 3, d.length);
        pRef.setA(d[i + 3]!);
    }
    public setPixel(x: number, y: number, p: RGBAPixelHDR): void {
        const i = (y * this.xSize + x) * 4,
            d = this.data!;
        checkArrayIndex(i, d.length);
        d[i] = p.getR();
        checkArrayIndex(i + 1, d.length);
        d[i + 1] = p.getG();
        checkArrayIndex(i + 2, d.length);
        d[i + 2] = p.getB();
        checkArrayIndex(i + 3, d.length);
        d[i + 3] = p.getA();
    }
}
