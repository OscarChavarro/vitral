import { ArrayList } from "../../../../java/util/ArrayList.js";
import type { RGBColorPalette } from "../palette/RGBColorPalette.js";
import { RGBAImageUncompressed } from "../image/RGBAImageUncompressed.js";
import { RGBImageUncompressed } from "../image/RGBImageUncompressed.js";

/**
An image of the Doom engine: a patch, a flat, a sprite or a texture made of
patches. Each texel is an index in the palette, or is transparent. The
offsets place a patch or a sprite from its origin (the engine draws a patch
at x - leftOffset, y - topOffset); they are 0 for flats and textures.
Rows go from the top: the texel (x, y) is at y * width + x.

Without arguments, an empty picture, of 0 x 0 texels; otherwise indexes and
opaque have width * height values. The C++ `unsigned char` lists are lists of
numbers from 0 to 255.
*/
export class DoomPicture {
    private readonly width: number;
    private readonly height: number;
    private readonly leftOffset: number;
    private readonly topOffset: number;
    private readonly indexes: ArrayList<number>;
    // 1 for an opaque texel, 0 for a transparent one
    private readonly opaque: ArrayList<number>;

    public constructor(
        inWidth = 0,
        inHeight = 0,
        inLeftOffset = 0,
        inTopOffset = 0,
        inIndexes: ArrayList<number> = new ArrayList<number>(),
        inOpaque: ArrayList<number> = new ArrayList<number>(),
    ) {
        this.width = inWidth;
        this.height = inHeight;
        this.leftOffset = inLeftOffset;
        this.topOffset = inTopOffset;
        this.indexes = new ArrayList<number>(inIndexes);
        this.opaque = new ArrayList<number>(inOpaque);
    }

    public getWidth(): number {
        return this.width;
    }

    public getHeight(): number {
        return this.height;
    }

    public getLeftOffset(): number {
        return this.leftOffset;
    }

    public getTopOffset(): number {
        return this.topOffset;
    }

    public isEmpty(): boolean {
        return this.width === 0 || this.height === 0;
    }

    public getIndex(x: number, y: number): number {
        return this.indexes.get(y * this.width + x);
    }

    public isOpaque(x: number, y: number): boolean {
        return this.opaque.get(y * this.width + x) !== 0;
    }

    /**
    Whether some texel is transparent
    */
    public hasTransparency(): boolean {
        for (let i = 0; i < this.opaque.size(); i++) {
            if (this.opaque.get(i) === 0) {
                return true;
            }
        }
        return false;
    }

    /**
    The bytes of each color of the palette, 256 * 3 (getColorAt gives a copy)
    */
    /// BORROW: `rgbRef`: valid during the call
    private static paletteBytes(palette: RGBColorPalette, rgbRef: Uint8Array): void {
        for (let i = 0; i < palette.size() && i < 256; i++) {
            const color = palette.getColorAt(i);
            if (color !== null) {
                rgbRef[i * 3] = Math.trunc(color.r() * 255.0 + 0.5);
                rgbRef[i * 3 + 1] = Math.trunc(color.g() * 255.0 + 0.5);
                rgbRef[i * 3 + 2] = Math.trunc(color.b() * 255.0 + 0.5);
            }
        }
    }

    /**
    The colors of the texels in the palette, black where they are transparent

    C++ passes each byte as a `char`; the image keeps the same 8 bits from the
    unsigned byte given here.
    */
    /// OWN (return): new object; the caller owns it
    public exportToRgbImage(palette: RGBColorPalette): RGBImageUncompressed {
        const rgb = new Uint8Array(256 * 3);
        DoomPicture.paletteBytes(palette, rgb);
        /// OWN: returned to the caller
        const image = new RGBImageUncompressed();
        image.init(this.width, this.height);
        for (let y = 0; y < this.height; y++) {
            for (let x = 0; x < this.width; x++) {
                const i = this.isOpaque(x, y) ? this.getIndex(x, y) * 3 : -1;
                if (i < 0) {
                    image.putPixel(x, y, 0, 0, 0);
                    continue;
                }
                image.putPixel(x, y, rgb[i]!, rgb[i + 1]!, rgb[i + 2]!);
            }
        }
        return image;
    }

    /**
    The colors of the texels in the palette, with an alpha of 0 where they are transparent and of 255 elsewhere
    */
    /// OWN (return): new object; the caller owns it
    public exportToRgbaImage(palette: RGBColorPalette): RGBAImageUncompressed {
        const rgb = new Uint8Array(256 * 3);
        DoomPicture.paletteBytes(palette, rgb);
        /// OWN: returned to the caller
        const image = new RGBAImageUncompressed();
        image.init(this.width, this.height);
        for (let y = 0; y < this.height; y++) {
            for (let x = 0; x < this.width; x++) {
                if (!this.isOpaque(x, y)) {
                    image.putPixel(x, y, 0, 0, 0, 0);
                    continue;
                }
                const i = this.getIndex(x, y) * 3;
                image.putPixel(x, y, rgb[i]!, rgb[i + 1]!, rgb[i + 2]!, 255);
            }
        }
        return image;
    }
}
