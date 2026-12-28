import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { CLONEABLE, type Cloneable } from "../../../../java/lang/Cloneable.js";
import { Image } from "./Image.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { RGBPixel } from "./RGBPixel.js";
import { RGBAPixel } from "./RGBAPixel.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";
import { byte, checkBufferIndex } from "./_pixel.js";
export class RGBAImageUncompressed extends Image implements Cloneable {
    // Java `implements Cloneable`, as a run-time marker
    public static readonly [CLONEABLE] = true;

    private data: Uint8Array | null = null;
    private xSize = 0;
    private ySize = 0;
    public dettach(): void {
        this.data = null;
    }
    public override getSizeInBytes(): number {
        return this.xSize * this.ySize * 4 + 16;
    }

    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image
    public override setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void {
        super.setArrayAllocator(inArrayAllocatorRef);
        if (this.data !== null) {
            const moved: Uint8Array = this.getArrayAllocator().allocateUint8Buffer(this.data.length);
            moved.set(this.data);
            this.data = moved;
        }
    }
    public init(w: number, h: number): boolean {
        return this.allocate(w, h);
    }
    public initNoFill(w: number, h: number): boolean {
        return this.data !== null && w === this.xSize && h === this.ySize ? true : this.allocate(w, h);
    }
    private allocate(w: number, h: number): boolean {
        try {
            this.data = this.getArrayAllocator().allocateUint8Buffer(w * h * 4);
            this.xSize = w;
            this.ySize = h;
            return true;
        } catch {
            this.data = null;
            return false;
        }
    }
    private at(x: number, y: number): number {
        return (this.xSize * (this.ySize - 1 - y) + x) * 4;
    }
    public putPixel(x: number, y: number, r: number | RGBAPixel, g?: number, b?: number, a?: number): void {
        const i = this.at(x, y),
            d = this.data!;
        if (r instanceof RGBAPixel) {
            checkBufferIndex(i, d.length);
            d[i] = r.getR();
            checkBufferIndex(i + 1, d.length);
            d[i + 1] = r.getG();
            checkBufferIndex(i + 2, d.length);
            d[i + 2] = r.getB();
            checkBufferIndex(i + 3, d.length);
            d[i + 3] = r.getA();
        } else {
            // Java only declares the `byte` overloads here, which store the
            // signed bytes as given; the three-argument one fills the alpha
            // channel with `(byte) -1`.
            checkBufferIndex(i, d.length);
            d[i] = r;
            checkBufferIndex(i + 1, d.length);
            d[i + 1] = g!;
            checkBufferIndex(i + 2, d.length);
            d[i + 2] = b!;
            checkBufferIndex(i + 3, d.length);
            d[i + 3] = a === undefined ? -1 : a;
        }
    }
    /// BORROW: `pRef`: valid during the call
    public override putPixelRgb(x: number, y: number, pRef: RGBPixel): void {
        const i = this.at(x, y),
            d = this.data!;
        checkBufferIndex(i, d.length);
        d[i] = pRef.getR();
        checkBufferIndex(i + 1, d.length);
        d[i + 1] = pRef.getG();
        checkBufferIndex(i + 2, d.length);
        d[i + 2] = pRef.getB();
        checkBufferIndex(i + 3, d.length);
        d[i + 3] = -1;
    }
    /// OWN (return): new object; the caller owns it
    public getPixel(x: number, y: number): RGBAPixel {
        /// OWN: `p`: returned to the caller
        const i = this.at(x, y),
            d = this.data!,
            p = new RGBAPixel();
        checkBufferIndex(i, d.length);
        p.setR(byte(d[i]!));
        checkBufferIndex(i + 1, d.length);
        p.setG(byte(d[i + 1]!));
        checkBufferIndex(i + 2, d.length);
        p.setB(byte(d[i + 2]!));
        checkBufferIndex(i + 3, d.length);
        p.setA(byte(d[i + 3]!));
        return p;
    }
    /// OWN (return): new object; the caller owns it
    public override getPixelRgb(x: number, y: number): RGBPixel;
    /// BORROW: `pRef`: valid during the call
    public override getPixelRgb(x: number, y: number, pRef: RGBPixel): void;
    public override getPixelRgb(x: number, y: number, pRef?: RGBPixel): RGBPixel | void {
        /// OWN: `q`: released at the end of this function
        /// OWN: `o`: returned to the caller
        const q = this.getPixel(x, y),
            o = new RGBPixel(q.getR(), q.getG(), q.getB());
        if (pRef) {
            pRef.setR(o.getR());
            pRef.setG(o.getG());
            pRef.setB(o.getB());
            return;
        }
        return o;
    }
    /// BORROW: `pRef`: valid during the call
    public getPixelRgba(x: number, y: number, pRef: RGBAPixel): void {
        /// OWN: released at the end of this function
        const q = this.getPixel(x, y);
        pRef.setR(q.getR());
        pRef.setG(q.getG());
        pRef.setB(q.getB());
        pRef.setA(q.getA());
    }
    public override getBytesPerPixel(): number {
        return 4;
    }

    public getXSize(): number {
        return this.xSize;
    }
    public getYSize(): number {
        return this.ySize;
    }
    /** An independent copy of the pixel bytes, as Java's `getRawImage()`. */
    /// OWN (return): new array, or null when it is empty; the caller owns it
    public getRawImage(): Int8Array {
        /// OWN: returned to the caller
        const copy: Int8Array = new Int8Array(this.getRawImageSizeInBytes());
        copy.set(new Int8Array(this.data!.buffer, this.data!.byteOffset, copy.length));
        return copy;
    }
    public getRawImageSizeInBytes(): number {
        return Math.imul(Math.imul(this.xSize, this.ySize), 4);
    }
    public override getRawImageDirectBuffer(): Uint8Array {
        return this.data!;
    }
    /// BORROW: `dataRef`: valid during the call
    public setRawImage(w: number, h: number, dataRef: Int8Array | Uint8Array): void {
        if (dataRef.length !== Math.imul(Math.imul(w, h), 4)) {
            throw new IllegalArgumentException(
                "Expected " +
                    Math.imul(Math.imul(w, h), 4) +
                    " bytes for a " +
                    w +
                    "x" +
                    h +
                    " RGBA image, but got " +
                    dataRef.length,
            );
        }
        this.initNoFill(w, h);
        this.data!.set(dataRef);
    }
    /// OWN (return): new object; the caller owns it
    public override clone(): RGBAImageUncompressed {
        super.clone();
        //Image parentCopy = (Image)super.clone();
        const xxSize = this.getXSize();
        const yySize = this.getYSize();
        let x: number;
        let y: number;

        /// OWN: returned to the caller
        const copy = new RGBAImageUncompressed();
        copy.init(xxSize, yySize);
        for (x = 0; x < xxSize; x++) {
            for (y = 0; y < yySize; y++) {
                copy.putPixel(x, y, this.getPixel(x, y));
            }
        }
        return copy;
    }
    /// OWN (return): new object; the caller owns it
    public exportToRgbImage(): RGBImageUncompressed {
        /// OWN: returned to the caller
        const out = new RGBImageUncompressed();
        out.init(this.xSize, this.ySize);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) {
                /// OWN: released at the end of this function
                const p = this.getPixel(x, y);
                out.putPixel(x, y, p.getR(), p.getG(), p.getB());
            }
        return out;
    }
}
