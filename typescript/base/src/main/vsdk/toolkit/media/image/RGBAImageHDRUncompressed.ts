import { RGBAPixelHDR } from "./RGBAPixelHDR.js";
import { checkArrayIndex } from "./_pixel.js";

/**
Image of four components of 16 bits by pixel. The image only stores the bits:
they are unsigned integers for the solid textures, and half precision floating
point numbers (a sign, 5 bits of exponent and 10 of mantissa, as the graphics
cards have them) for the images of `ImagePersistenceExr`.

In memory, rows are ordered from the top one (y = 0) to the bottom one.
*/
export class RGBAImageHDRUncompressed {
    public static readonly COMPONENTS_PER_PIXEL = 4;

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
        this.data = new Uint16Array(w * h * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL);
    }
    /// BORROW: `pRef`: valid during the call
    public getPixel(x: number, y: number, pRef: RGBAPixelHDR): void {
        const i = (y * this.xSize + x) * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL,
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
        const i = (y * this.xSize + x) * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL,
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

    /**
    The components themselves (no copy): `COMPONENTS_PER_PIXEL` numbers by
    pixel, red, green, blue and alpha, from the top row.
    */
    /// BORROW (return): storage of this object; valid until `allocate` or its end.
    public getRawImageDirectBuffer(): Uint16Array {
        return this.data!;
    }
}
