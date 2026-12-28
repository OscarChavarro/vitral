import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { Image } from "./Image.js";
import { RGBPixel } from "./RGBPixel.js";
import { signedByte, unsigned } from "./_pixel.js";

/**
Current class is a specific low level implementation of an uncompressed
16 bits per pixel image over a byte array: a gray level and its transparency.
It also holds any other image of two channels of 8 bits by pixel.

Pixel coordinates have their origin on the upper left corner. In memory, as in
`RGBAImageUncompressed`, rows are ordered from the bottom one to the top one,
and from left to right on each row: `getRawImage`, `getRawImageDirectBuffer`
and `setRawImage` use that order.
*/
export class GrayAlphaImageUncompressed extends Image {
    private width = 0;
    private height = 0;
    /// OWN: array of the allocator, held until replaced or released with this object
    private data: Uint8Array | null = null;
    public override getSizeInBytes(): number {
        return this.width * this.height * 2 + 16;
    }

    public override getBytesPerPixel(): number {
        return 2;
    }

    public override getXSize(): number {
        return this.width;
    }

    public override getYSize(): number {
        return this.height;
    }

    /** Also moves the pixels the image holds to the new allocator. */
    /// BORROW: `allocator`: allocator of the caller; must outlive this image.
    public override setArrayAllocator(allocator: ArrayAllocator | null): void {
        super.setArrayAllocator(allocator);
        if (this.data) {
            const moved = this.getArrayAllocator().allocateUint8Buffer(this.data.length);
            moved.set(this.data);
            this.data = moved;
        }
    }

    public override init(w: number, h: number): boolean {
        try {
            this.data = this.getArrayAllocator().allocateUint8Buffer(w * h * 2);
            this.width = w;
            this.height = h;
            return true;
        } catch {
            this.data = null;
            return false;
        }
    }

    public override initNoFill(w: number, h: number): boolean {
        return (this.data !== null && this.width === w && this.height === h) || this.init(w, h);
    }

    private index(x: number, y: number): number {
        return ((this.height - 1 - y) * this.width + x) * 2;
    }

    public putPixel(x: number, y: number, gray: number, alpha: number): void {
        const pos = this.index(x, y);
        this.data![pos] = gray;
        this.data![pos + 1] = alpha;
    }

    public getGray(x: number, y: number): number {
        return signedByte(this.data![this.index(x, y)]!);
    }

    public getAlpha(x: number, y: number): number {
        return signedByte(this.data![this.index(x, y) + 1]!);
    }

    /** The gray is the average of the three components, and the pixel is opaque. */
    /// BORROW: `p`: valid during the call.
    public override putPixelRgb(x: number, y: number, p: RGBPixel): void {
        this.putPixel(x, y, Math.trunc((unsigned(p.getR()) + unsigned(p.getG()) + unsigned(p.getB())) / 3), 255);
    }

    public override getPixelRgb(x: number, y: number): RGBPixel;
    public override getPixelRgb(x: number, y: number, p: RGBPixel): void;
    public override getPixelRgb(x: number, y: number, p?: RGBPixel): RGBPixel | void {
        const gray = this.getGray(x, y);
        if (!p) return new RGBPixel(gray, gray, gray);
        p.setR(gray);
        p.setG(gray);
        p.setB(gray);
    }

    /** A copy of the pixels. */
    /// OWN (return): new array; the caller holds it.
    public getRawImage(): Int8Array {
        return new Int8Array(this.data!);
    }

    /** The pixels themselves (no copy), in the order of `getRawImage`. */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    public override getRawImageDirectBuffer(): Uint8Array | null {
        return this.data;
    }

    public setRawImage(w: number, h: number, data: Int8Array | Uint8Array): void {
        if (data.length !== w * h * 2) throw new RangeError("Invalid gray-alpha image length");
        this.initNoFill(w, h);
        this.data!.set(data);
    }
}
