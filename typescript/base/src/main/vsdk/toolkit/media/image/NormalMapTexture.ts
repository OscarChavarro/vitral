import type { ArrayAllocator } from "../../common/memoryManagement/ArrayAllocator.js";
import { NormalMap } from "./NormalMap.js";
import { RGBImageUncompressed } from "./RGBImageUncompressed.js";

/**
Float normal-map snapshot with an RGB8 preview.

Java keeps the float samples in a direct `FloatBuffer` (for OpenGL), which
`ArrayAllocator` does not give; here they are a typed array, allocated by the
allocator of the image and moved with its pixels by `setArrayAllocator`, so
the workers that decode a scene in shared memory share them too.
*/
export class NormalMapTexture extends RGBImageUncompressed {
    private floatSamples: Float32Array;
    public constructor(source: NormalMap) {
        super();
        const w = source.getXSize(),
            h = source.getYSize();
        this.init(w, h);
        this.floatSamples = this.getArrayAllocator().allocateFloat32(w * h * 3);
        let i = 0;
        for (let y = h - 1; y >= 0; y--)
            for (let x = 0; x < w; x++) {
                const n = source.getNormal(x, y)!.normalized();
                const r = (n.x() + 1) / 2,
                    g = (n.y() + 1) / 2,
                    b = (n.z() + 1) / 2;
                this.floatSamples[i++] = r;
                this.floatSamples[i++] = g;
                this.floatSamples[i++] = b;
                this.putPixel(x, y, r * 255, g * 255, b * 255);
            }
    }

    /** Also moves the float samples to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image
    public override setArrayAllocator(inArrayAllocatorRef: ArrayAllocator | null): void {
        super.setArrayAllocator(inArrayAllocatorRef);
        // The constructor of the superclass may call it before the samples exist
        if (this.floatSamples !== undefined) {
            const moved: Float32Array = this.getArrayAllocator().allocateFloat32(this.floatSamples.length);
            moved.set(this.floatSamples);
            this.floatSamples = moved;
        }
    }

    /// BORROW (return): storage of the samples of this texture; valid while it lives
    public getFloatSamples(): Float32Array {
        return this.floatSamples;
    }
}
