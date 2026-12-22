import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { HeapArrayAllocator } from "../../common/memoryManagement/HeapArrayAllocator.js";
import { MediaEntity } from "../MediaEntity.js";
import { IndexedColorImageUncompressed } from "./IndexedColorImageUncompressed.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";
import { RGBAImageUncompressed } from "./RGBAImageUncompressed.js";
import { RGBColorPalette } from "../palette/RGBColorPalette.js";
import { byte, checkArrayIndex } from "./_pixel.js";
export class ZBuffer extends MediaEntity {
    private depth: Float32Array;
    private xSize: number;
    private ySize: number;
    // Allocates the depth array (null: the heap)
    private arrayAllocator: ArrayAllocator | null = null;

    /**
    The allocator of the depth array: the depths move to an array of the
    given allocator now (the constructors allocate them, with the heap), and
    `setZBuffer` uses it too
    */
    public setArrayAllocator(inArrayAllocator: ArrayAllocator | null): void {
        this.arrayAllocator = inArrayAllocator;
        const moved = this.getArrayAllocator().allocateFloat32(this.depth.length);
        moved.set(this.depth);
        this.depth = moved;
    }

    /** @return the allocator of the buffer, `HeapArrayAllocator` by default */
    public getArrayAllocator(): ArrayAllocator {
        return this.arrayAllocator !== null ? this.arrayAllocator : HeapArrayAllocator.getInstance();
    }

    public override getSizeInBytes(): number {
        return (
            this.xSize * this.ySize * ZBuffer.FLOAT_SIZE_IN_BYTES +
            2 * ZBuffer.INT_SIZE_IN_BYTES +
            2 * ZBuffer.POINTER_SIZE_IN_BYTES
        );
    }

    public constructor(width: number | Float32Array, height: number, maybeHeight?: number) {
        super();
        if (width instanceof Float32Array) {
            this.xSize = height;
            this.ySize = maybeHeight!;
            this.depth = this.getArrayAllocator().allocateFloat32(this.xSize * this.ySize);
            let p = 0;
            for (let y = this.ySize - 1; y >= 0; y--)
                for (let x = 0; x < this.xSize; x++) this.depth[this.xSize * y + x] = width[p++]!;
        } else {
            this.xSize = width;
            this.ySize = height;
            this.depth = this.getArrayAllocator().allocateFloat32(width * height);
        }
    }

    public getXSize(): number {
        return this.xSize;
    }

    public getYSize(): number {
        return this.ySize;
    }

    public getZBuffer(): Float32Array {
        return this.depth;
    }

    public getZ(x: number, y: number): number {
        const pos = this.xSize * y + x;
        checkArrayIndex(pos, this.depth.length);
        return this.depth[pos]!;
    }

    public setZBuffer(d: Float32Array): void {
        this.depth = this.getArrayAllocator().allocateFloat32(d.length);
        this.depth.set(d);
    }

    public setZ(x: number, y: number, v: number): void {
        const pos = this.xSize * y + x;
        checkArrayIndex(pos, this.depth.length);
        this.depth[pos] = v;
    }

    public exportIndexedColorImage(): IndexedColorImageUncompressed {
        const o = new IndexedColorImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let y = 0, p = 0; y < this.ySize; y++)
            for (let x = 0; x < this.xSize; x++, p++)
                o.putPixel(x, y, Math.trunc(Math.max(0, Math.min(1, this.depth[p]!)) * 255));
        return o;
    }

    public exportRGBImage(p: RGBColorPalette): RGBImageUncompressed {
        const o = new RGBImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let y = 0, k = 0; y < this.ySize; y++)
            for (let x = 0; x < this.xSize; x++, k++) {
                const c = p.evalLinear(Math.max(0, Math.min(1, this.depth[k]!)));
                o.putPixel(x, y, byte(c.r() * 256), byte(c.g() * 256), byte(c.b() * 256));
            }
        return o;
    }

    public exportRGBAImage(p: RGBColorPalette): RGBAImageUncompressed {
        const o = new RGBAImageUncompressed();
        o.init(this.xSize, this.ySize);
        for (let y = 0, k = 0; y < this.ySize; y++)
            for (let x = 0; x < this.xSize; x++, k++) {
                const c = p.evalLinear(Math.max(0, Math.min(1, this.depth[k]!)));
                o.putPixel(x, y, byte(c.r() * 256), byte(c.g() * 256), byte(c.b() * 256));
            }
        return o;
    }
}
