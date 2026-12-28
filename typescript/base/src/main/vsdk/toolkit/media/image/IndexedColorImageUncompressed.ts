import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { Image } from "./Image.js";
import { RGBColorPalette } from "../palette/RGBColorPalette.js";
import { RGBPixel } from "./RGBPixel.js";
import { RGBAImageUncompressed } from "./RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";
import { ColorRgb } from "../../common/color/ColorRgb.js";
import { byte, checkArrayIndex, javaIntCast, unsigned } from "./_pixel.js";
import { VSDK } from "../../common/VSDK.js";
export class IndexedColorImageUncompressed extends Image {
    private data: Int8Array | null = null;
    private xSize = 0;
    private ySize = 0;
    /// OWN: released with this object and when `setColorTable` replaces it
    private colorTable: RGBColorPalette;
    /// OWN: `colorTable`: ownership passes to this image; released with it; null for a new gray palette
    public constructor(colorTable: RGBColorPalette | null = null) {
        super();
        this.colorTable = colorTable ?? new RGBColorPalette();
    }

    public override getSizeInBytes(): number {
        return (
            this.xSize * this.ySize +
            3 * IndexedColorImageUncompressed.INT_SIZE_IN_BYTES +
            IndexedColorImageUncompressed.POINTER_SIZE_IN_BYTES
        );
    }

    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image
    public override setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void {
        super.setArrayAllocator(inArrayAllocatorRef);
        if (this.data !== null) {
            const bytes: Uint8Array = this.getArrayAllocator().allocateUint8(this.data.length);
            const moved: Int8Array = new Int8Array(bytes.buffer, bytes.byteOffset, this.data.length);
            moved.set(this.data);
            this.data = moved;
        }
    }

    public init(w: number, h: number): boolean {
        return this.allocate(w, h);
    }

    public initNoFill(w: number, h: number): boolean {
        return this.allocate(w, h);
    }

    private allocate(w: number, h: number): boolean {
        try {
            // Java `byte`: a signed view of the bytes of the allocator
            const bytes = this.getArrayAllocator().allocateUint8(w * h);
            this.data = new Int8Array(bytes.buffer, bytes.byteOffset, bytes.length);
            this.xSize = w;
            this.ySize = h;
            return true;
        } catch {
            this.data = null;
            return false;
        }
    }

    public override getBytesPerPixel(): number {
        return 1;
    }

    public getXSize(): number {
        return this.xSize;
    }

    public getYSize(): number {
        return this.ySize;
    }

    /** @return true: the first row in memory is the top one */
    public override isRawImageFromTop(): boolean {
        return true;
    }

    /**
    The pixels themselves (no copy), in the order of `getRawImage`: to read
    or modify the image without copying it. Null if not initialized.
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    public override getRawImageDirectBuffer(): Uint8Array | null {
        const data = this.data;
        return data ? new Uint8Array(data.buffer, data.byteOffset, data.length) : null;
    }

    /// BORROW (return): attribute `data`; valid until the image is made again
    public getRawImage(): Int8Array {
        return this.data!;
    }

    /** Java overload `putPixel(int x, int y, int val)`: clamps `val` to 0..255. */
    public putPixel(x: number, y: number, v: number): void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        this.data![index] = byte(v);
    }

    /**
    Java overload `putPixel(int x, int y, byte val)`: stores the signed byte
    as is. TypeScript numbers cannot select an overload by the Java `byte`
    type, so this overload has its own name.
    */
    public putPixelByte(x: number, y: number, v: number): void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        this.data![index] = v;
    }

    public override getPixel8bitGrayScale(x: number, y: number): number {
        checkArrayIndex(this.xSize * y + x, this.data!.length);
        return this.data![this.xSize * y + x]!;
    }

    public getPixel(x: number, y: number): number {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        return unsigned(this.data![index]!);
    }

    /// OWN (return): new object; the caller owns it
    public override getPixelRgb(x: number, y: number): RGBPixel;
    /// BORROW: `pRef`: valid during the call
    public override getPixelRgb(x: number, y: number, pRef: RGBPixel): void;
    public override getPixelRgb(x: number, y: number, pRef?: RGBPixel): RGBPixel | void {
        const index = this.xSize * y + x;
        checkArrayIndex(index, this.data!.length);
        // Indexes beyond the palette take its last color
        const color: ColorRgb = this.colorTable.getColorAt(
            Math.min(VSDK.signedByte2unsignedInteger(this.data![index]!), this.colorTable.size() - 1),
        )!;

        /// BORROW: parameter `pRef`; valid in this function
        const targetRef: RGBPixel = pRef ?? new RGBPixel();
        targetRef.setR(VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.r() * 255.0 + 0.5)));
        targetRef.setG(VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.g() * 255.0 + 0.5)));
        targetRef.setB(VSDK.unsigned8BitInteger2signedByte(javaIntCast(color.b() * 255.0 + 0.5)));
        if (pRef) {
            return;
        }
        return targetRef;
    }

    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end
    public getColorTable(): RGBColorPalette {
        return this.colorTable;
    }

    /// OWN: `p`: ownership passes to this image; released with it; the previous one stays with its owner
    public setColorTable(p: RGBColorPalette): void {
        this.colorTable = p;
    }

    /// BORROW: `pRef`: valid during the call
    public putPixelRgb(x: number, y: number, pRef: RGBPixel): void {
        this.putPixel(
            x,
            y,
            this.colorTable.selectNearestIndexToRgb(
                new ColorRgb(unsigned(pRef.getR()) / 255, unsigned(pRef.getG()) / 255, unsigned(pRef.getB()) / 255),
            ),
        );
    }

    /// OWN (return): new object; the caller owns it
    public exportToRgbImage(): RGBImageUncompressed {
        /// OWN: returned to the caller
        const o = new RGBImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) o.putPixel(x, y, this.getPixelRgb(x, y));
        return o;
    }

    /// OWN (return): new object; the caller owns it
    public exportToRgbaImage(): RGBAImageUncompressed {
        /// OWN: returned to the caller
        const o = new RGBAImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let x = 0; x < this.xSize; x++)
            for (let y = 0; y < this.ySize; y++) {
                const q = this.getPixel(x, y);
                o.putPixel(x, y, q, q, q, -128);
            }
        return o;
    }
}
