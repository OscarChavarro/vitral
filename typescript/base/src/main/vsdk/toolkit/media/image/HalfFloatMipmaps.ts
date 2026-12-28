import { RGBAImageHDRUncompressed } from "./RGBAImageHDRUncompressed.js";

/**
The smaller versions of the images whose components are half precision
floating point numbers (`RGBAImageHDRUncompressed`), and those numbers.
*/
export class HalfFloatMipmaps {
    /** The bits of a 1. */
    public static readonly ONE = 0x3c00;
    private static readonly value = new Float32Array(1);
    private static readonly bits = new Uint32Array(HalfFloatMipmaps.value.buffer);

    /**
    The exponent and the mantissa go to their places in a number of 32 bits.
    The exponents of both kinds start at different numbers, and a product
    corrects it.
    */
    public static decode(bits: number): number {
        this.bits[0] = ((bits & 0x7fff) << 13) | ((bits & 0x8000) << 16);
        return Math.fround(this.value[0]! * 2 ** 112);
    }

    /** The closest one, or an infinite if it is too large. */
    public static encode(value: number): number {
        this.value[0] = value;
        const wide = this.bits[0]!;
        const sign = (wide >>> 16) & 0x8000;
        const size = Math.abs(this.value[0]!);
        if (Number.isNaN(size)) return sign | 0x7e00;
        if (size >= 65520) return sign | 0x7c00;
        // Round ties to even, including the subnormal range.
        if (size < 2 ** -14) {
            const scaled = size * 2 ** 24;
            const lower = Math.floor(scaled);
            return sign | (scaled - lower === 0.5 ? lower + (lower & 1) : Math.round(scaled));
        }
        const adjusted = (wide & 0x7fffffff) - (112 << 23);
        const bits = adjusted >> 13;
        const rest = adjusted & 0x1fff;
        return sign | (bits + (rest > 0x1000 || (rest === 0x1000 && (bits & 1) !== 0) ? 1 : 0));
    }

    /** @return the half in each side that has more than a pixel: the average of each four points */
    /// BORROW: `image`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static createHalf(image: RGBAImageHDRUncompressed): RGBAImageHDRUncompressed {
        const width = image.getXSize(),
            height = image.getYSize();
        const half = new RGBAImageHDRUncompressed();
        half.allocate(Math.max(1, width >> 1), Math.max(1, height >> 1));
        const source = image.getRawImageDirectBuffer(),
            target = half.getRawImageDirectBuffer();
        const dx = width > 1 ? 4 : 0,
            dy = height > 1 ? width * 4 : 0;
        let output = 0;
        for (let y = 0; y < half.getYSize(); y++) {
            for (let x = 0; x < half.getXSize(); x++) {
                for (let c = 0; c < 4; c++) {
                    const i = (2 * y * width + 2 * x) * 4 + c;
                    const top = Math.fround(this.decode(source[i]!) + this.decode(source[i + dx]!));
                    const sum = Math.fround(top + this.decode(source[i + dy]!));
                    target[output++] = this.encode(Math.fround(sum + this.decode(source[i + dy + dx]!)) / 4);
                }
            }
        }
        return half;
    }
}
