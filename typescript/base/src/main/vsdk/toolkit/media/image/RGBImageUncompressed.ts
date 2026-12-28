import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { CLONEABLE, type Cloneable } from "../../../../java/lang/Cloneable.js";
import { Image } from "./Image.js";
import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";
import { RGBPixel } from "./RGBPixel.js";
import { byte, checkBufferIndex } from "./_pixel.js";
import { RGBAImageUncompressed } from "./RGBAImageUncompressed.js";
import { RGBAPixel } from "./RGBAPixel.js";
export class RGBImageUncompressed extends Image implements Cloneable {
    // Java `implements Cloneable`, as a run-time marker
    public static readonly [CLONEABLE] = true;

    private data: Uint8Array | null = null;
    private xSize = 0;
    private ySize = 0;
    private rowStride = 0;
    public dettach(): void {
        this.data = null;
    }
    public override getSizeInBytes(): number {
        return this.xSize * this.ySize * 3 + 16;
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
            this.data = this.getArrayAllocator().allocateUint8Buffer(w * h * 3);
            this.xSize = w;
            this.ySize = h;
            this.rowStride = w * 3;
            return true;
        } catch {
            this.data = null;
            return false;
        }
    }
    private at(x: number, y: number): number {
        return (this.ySize - 1 - y) * this.rowStride + x * 3;
    }
    public putPixel(x: number, y: number, r: number | RGBPixel, g?: number, b?: number): void {
        const i = this.at(x, y),
            d = this.data!;
        if (r instanceof RGBPixel) {
            checkBufferIndex(i, d.length);
            d[i] = r.getR();
            checkBufferIndex(i + 1, d.length);
            d[i + 1] = r.getG();
            checkBufferIndex(i + 2, d.length);
            d[i + 2] = r.getB();
        } else {
            // Java only declares the `byte` overload here, which stores the
            // signed byte as given; the unsigned backing array wraps it back.
            checkBufferIndex(i, d.length);
            d[i] = r;
            checkBufferIndex(i + 1, d.length);
            d[i + 1] = g!;
            checkBufferIndex(i + 2, d.length);
            d[i + 2] = b!;
        }
    }
    /// BORROW: `pRef`: valid during the call
    public override putPixelRgb(x: number, y: number, pRef: RGBPixel): void {
        this.putPixel(x, y, pRef);
    }
    /// OWN (return): new object; the caller owns it
    public getPixel(x: number, y: number): RGBPixel {
        /// OWN: `p`: returned to the caller
        const i = this.at(x, y),
            d = this.data!,
            p = new RGBPixel();
        checkBufferIndex(i, d.length);
        p.setR(byte(d[i]!));
        checkBufferIndex(i + 1, d.length);
        p.setG(byte(d[i + 1]!));
        checkBufferIndex(i + 2, d.length);
        p.setB(byte(d[i + 2]!));
        return p;
    }
    /// OWN (return): new object; the caller owns it
    public override getPixelRgb(x: number, y: number): RGBPixel;
    /// BORROW: `pRef`: valid during the call
    public override getPixelRgb(x: number, y: number, pRef: RGBPixel): void;
    public override getPixelRgb(x: number, y: number, pRef?: RGBPixel): RGBPixel | void {
        /// OWN: returned to the caller
        const v = this.getPixel(x, y);
        if (pRef) {
            pRef.setR(v.getR());
            pRef.setG(v.getG());
            pRef.setB(v.getB());
            return;
        }
        return v;
    }
    public override getBytesPerPixel(): number {
        return 3;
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
        return Math.imul(Math.imul(this.xSize, this.ySize), 3);
    }
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends
    public override getRawImageDirectBuffer(): Uint8Array {
        return this.data!;
    }
    /// BORROW: `dataRef`: valid during the call
    public setRawImage(w: number, h: number, dataRef: Int8Array | Uint8Array): void {
        if (dataRef.length !== Math.imul(Math.imul(w, h), 3)) {
            throw new IllegalArgumentException(
                "Expected " +
                    Math.imul(Math.imul(w, h), 3) +
                    " bytes for a " +
                    w +
                    "x" +
                    h +
                    " RGB image, but got " +
                    dataRef.length,
            );
        }
        this.initNoFill(w, h);
        this.data!.set(dataRef);
    }
    /// OWN (return): new object; the caller owns it
    public override clone(): RGBImageUncompressed {
        super.clone();
        //Image parentCopy = (Image)super.clone();
        const xxSize = this.getXSize();
        const yySize = this.getYSize();
        let x: number;
        let y: number;

        /// OWN: returned to the caller
        const copy = new RGBImageUncompressed();
        copy.init(xxSize, yySize);
        for (x = 0; x < xxSize; x++) {
            for (y = 0; y < yySize; y++) {
                copy.putPixel(x, y, this.getPixel(x, y));
            }
        }
        return copy;
    }
    /// OWN (return): new object; the caller owns it
    public cloneToRgba(): RGBAImageUncompressed {
        /// OWN: returned to the caller
        const copy = new RGBAImageUncompressed();
        copy.init(this.xSize, this.ySize);
        /// OWN: released at the end of this function
        const target = new RGBAPixel();
        target.setA(-1);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) {
                /// OWN: released at the end of this function
                const source = this.getPixel(x, y);
                target.setR(source.getR());
                target.setG(source.getG());
                target.setB(source.getB());
                copy.putPixel(x, y, target);
            }
        return copy;
    }
    /**
    Java's current direct-buffer disposal implementation is intentionally a
    no-op; only the `Entity` event is emitted.
    */
    public override dispose(): void {
        super.dispose();
    }
}
