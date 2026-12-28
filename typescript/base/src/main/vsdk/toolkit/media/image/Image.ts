import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../common/memoryManagement/HeapArrayAllocator.js";
import { MediaEntity } from "../MediaEntity.js";
import type { RGBPixel } from "./RGBPixel.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { unsigned, byte, javaIntCast, positiveMod } from "./_pixel.js";
export abstract class Image extends MediaEntity {
    // Allocates the pixel arrays (null: the heap)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must outlive this image
    private arrayAllocatorRef: ArrayAllocator | null = null;

    /**
    The allocator of the pixel arrays: the subclasses that hold their pixels
    in an array move them to the given allocator now, and the arrays the image
    creates from now on (`init`, `initNoFill`, `allocate`) use it too
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image
    public setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void {
        this.arrayAllocatorRef = inArrayAllocatorRef;
    }

    /** @return the allocator of the image, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the setter
    public getArrayAllocator(): ArrayAllocator {
        return this.arrayAllocatorRef !== null ? this.arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    public abstract init(w: number, h: number): boolean;
    public abstract initNoFill(w: number, h: number): boolean;

    /**
    How many bytes each pixel has in the buffer of `getRawImageDirectBuffer`:
    1 for `IndexedColorImageUncompressed`, 2 for
    `GrayAlphaImageUncompressed`, 3 for `RGBImageUncompressed` and 4 for
    `RGBAImageUncompressed`.
    @return the bytes of a pixel, or 0 if the image does not keep its pixels
    as whole bytes (i.e. the compressed ones)
    */
    public getBytesPerPixel(): number {
        return 0;
    }

    /**
    Tells the order of the rows in the buffer of `getRawImageDirectBuffer`.
    The images of colors begin with the bottom row, as OpenGL expects, and
    `IndexedColorImageUncompressed` begins with the top one.
    @return true if the first row in memory is the top one (y = 0)
    */
    public isRawImageFromTop(): boolean {
        return false;
    }

    /**
    The buffer of the image itself, without copying it, to read or modify many
    pixels at once. It is the way to handle an image whose class is not
    known, together with `getBytesPerPixel` and `isRawImageFromTop`.
    @return the buffer, or null if the image is empty or it has no array of
    bytes
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    public getRawImageDirectBuffer(): Uint8Array | null {
        return null;
    }

    public abstract getXSize(): number;
    public abstract getYSize(): number;
    /// BORROW: `pRef`: valid during the call
    public abstract putPixelRgb(x: number, y: number, pRef: RGBPixel): void;
    /// OWN (return): new object; the caller owns it
    public abstract getPixelRgb(x: number, y: number): RGBPixel;
    /// BORROW: `pRef`: valid during the call
    public abstract getPixelRgb(x: number, y: number, pRef: RGBPixel): void;
    public getPixel8bitGrayScale(x: number, y: number): number {
        /// OWN: released at the end of this function
        const p = this.getPixelRgb(x, y);
        return byte((unsigned(p.getR()) + unsigned(p.getG()) + unsigned(p.getB())) / 3);
    }
    public getColorRgbNearest(x: number, y: number): ColorRgb {
        const i = Math.min(Math.floor((x - Math.floor(x)) * this.getXSize()), this.getXSize() - 1);
        const j = Math.min(Math.floor((y - Math.floor(y)) * this.getYSize()), this.getYSize() - 1);
        /// OWN: released at the end of this function
        const p = this.getPixelRgb(i, j);
        return new ColorRgb(unsigned(p.getR()) / 255, unsigned(p.getG()) / 255, unsigned(p.getB()) / 255);
    }
    public getColorRgbBiLinear(x: number, y: number): ColorRgb {
        const w = this.getXSize(),
            h = this.getYSize(),
            u = x - Math.floor(x),
            v = y - Math.floor(y),
            U = u * w,
            V = v * h,
            i0 = positiveMod(javaIntCast(Math.floor(U)), w),
            j0 = positiveMod(javaIntCast(Math.floor(V)), h),
            i1 = positiveMod(i0 + 1, w),
            j1 = positiveMod(j0 + 1, h),
            du = U - Math.floor(U),
            dv = V - Math.floor(V);
        const c = (i: number, j: number) => {
            /// OWN: released at the end of this function
            const p = this.getPixelRgb(i, j);
            return new ColorRgb(unsigned(p.getR()) / 255, unsigned(p.getG()) / 255, unsigned(p.getB()) / 255);
        };
        const F00 = c(i0, j0),
            F10 = c(i1, j0),
            F01 = c(i0, j1),
            F11 = c(i1, j1);

        // Java's two horizontal interpolations, then the vertical one; the
        // grouping is kept so that every rounding step matches
        const FU0 = new ColorRgb(
            F00.r() + du * (F10.r() - F00.r()),
            F00.g() + du * (F10.g() - F00.g()),
            F00.b() + du * (F10.b() - F00.b()),
        );

        const FU1 = new ColorRgb(
            F01.r() + du * (F11.r() - F01.r()),
            F01.g() + du * (F11.g() - F01.g()),
            F01.b() + du * (F11.b() - F01.b()),
        );

        return new ColorRgb(
            FU0.r() + dv * (FU1.r() - FU0.r()),
            FU0.g() + dv * (FU1.g() - FU0.g()),
            FU0.b() + dv * (FU1.b() - FU0.b()),
        );
    }
    public createTestPattern(): void {
        const p = this.getPixelRgb(0, 0);
        for (let i = 0; i < this.getXSize(); i++)
            for (let j = 0; j < this.getYSize(); j++) {
                const gray = (i % 2 !== 0 && j % 2 === 0) || (j % 2 !== 0 && i % 2 === 0) ? -1 : 0;
                p.setR(gray);
                p.setG(gray);
                p.setB(gray);
                if (j === Math.trunc(this.getYSize() / 2)) {
                    p.setR(-1);
                    p.setG(0);
                    p.setB(0);
                }
                if (i === Math.trunc(this.getXSize() / 2)) {
                    p.setR(0);
                    p.setB(0);
                    p.setG(-1);
                }
                this.putPixelRgb(i, j, p);
            }
    }
}
