import type { ColorRgb } from "../common/color/ColorRgb.js";
import { RGBAImageUncompressed } from "../media/image/RGBAImageUncompressed.js";

/**
Port of `vsdk.toolkit.render.LabelImageComposer`.

Technology independent steps of the `LabelImageProvider`s:

- For providers that rasterize glyphs themselves (i.e. FreeType): the UTF-8
  decoding of the text (`decodeUtf8`), the size of the label
  (`calculateLabelWidth`, `calculateLabelHeight`, with a `MARGIN` around
  the text), the accumulation of the coverage of each glyph
  (`addGlyphCoverage`, maximum of the coverages, clipped to the label) and
  the composition of the coverage into an image of the text color whose
  alpha is the coverage (`composeCoverageImage`, rows flipped so the image
  starts at the bottom row).
- For providers that draw strings (i.e. Java2D): the passes of a bordered
  label: the text in the background color at `BORDER_PASS_OFFSETS`, then
  in the foreground color at `BORDER_FOREGROUND_OFFSET`, on an image
  `BORDER_GROWTH` pixels wider and higher than the text.

Java's `byte[]` is an `Int8Array`, its `int[]` an `Int32Array` (or an array
of integers) and its `long[]` of code points an array of numbers (a code
point takes at most 21 bits).
*/
export class LabelImageComposer {
    /// Pixels around the text of a rasterized label
    public static readonly MARGIN: number = 2;
    /// Offsets (x, y) of the background passes of a bordered label
    public static readonly BORDER_PASS_OFFSETS: readonly (readonly number[])[] = [
        [0, 1],
        [2, 1],
        [1, 0],
        [1, 2],
    ];
    /// Offset (x, y) of the foreground pass of a bordered label
    public static readonly BORDER_FOREGROUND_OFFSET: readonly number[] = [1, 1];
    /// Extra width and height of a bordered label
    public static readonly BORDER_GROWTH: number = 2;

    private constructor() {}

    /**
    @param bytesRef UTF-8 text (it ends at its first zero byte, if any)
    @return its code points; a lead byte takes the continuation bytes that
    follow it, up to the ones it announces (malformed sequences are not
    rejected)
    */
    /// BORROW: `bytesRef`: valid during the call
    public static decodeUtf8(bytesRef: ArrayLike<number>): number[] {
        const codePoints: number[] = [];
        let i: number = 0;

        while (i < bytesRef.length && bytesRef[i] !== 0) {
            let c: number = bytesRef[i]! & 0xff;
            let extra: number = 0;

            if ((c & 0xe0) === 0xc0) {
                c &= 0x1f;
                extra = 1;
            } else if ((c & 0xf0) === 0xe0) {
                c &= 0x0f;
                extra = 2;
            } else if ((c & 0xf8) === 0xf0) {
                c &= 0x07;
                extra = 3;
            }
            i++;
            for (; extra > 0 && i < bytesRef.length && (bytesRef[i]! & 0xc0) === 0x80; extra--, i++) {
                c = (c << 6) | (bytesRef[i]! & 0x3f);
            }
            codePoints.push(c);
        }
        return codePoints;
    }

    /**
    @param textWidth sum of the advances of the glyphs, in pixels
    @return width of the label: the text and the margins, at least 1
    */
    public static calculateLabelWidth(textWidth: number): number {
        return Math.max(1, textWidth + 2 * LabelImageComposer.MARGIN);
    }

    /**
    @param ascender pixels above the baseline
    @param descender pixels below the baseline
    @return height of the label: the line and the margins, at least 1
    */
    public static calculateLabelHeight(ascender: number, descender: number): number {
        return Math.max(1, ascender + descender + 2 * LabelImageComposer.MARGIN);
    }

    /**
    Accumulates the coverage of a glyph: each covered pixel keeps the maximum
    of its coverage and the glyph's; the pixels out of the label are skipped.
    @param coverageRef coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param glyphRef coverage of the glyph (0 to 255), `pitch` values per row
    @param glyphWidth columns of the glyph
    @param glyphRows rows of the glyph
    @param pitch values per row of the glyph
    @param x0 column of the label where the glyph starts (pen position plus
    the left bearing of the glyph)
    @param y0 row of the label where the glyph starts (baseline minus the top
    bearing of the glyph)
    */
    /// BORROW: `coverageRef`, `glyphRef`: valid during the call
    public static addGlyphCoverage(
        coverageRef: Int32Array | number[],
        width: number,
        height: number,
        glyphRef: ArrayLike<number>,
        glyphWidth: number,
        glyphRows: number,
        pitch: number,
        x0: number,
        y0: number,
    ): void {
        for (let y: number = 0; y < glyphRows; y++) {
            const ty: number = y0 + y;
            if (ty < 0 || ty >= height) {
                continue;
            }
            for (let x: number = 0; x < glyphWidth; x++) {
                const tx: number = x0 + x;
                if (tx < 0 || tx >= width) {
                    continue;
                }
                const a: number = glyphRef[y * pitch + x]!;
                const at: number = ty * width + tx;
                coverageRef[at] = Math.max(coverageRef[at]!, a);
            }
        }
    }

    /**
    @param coverageRef coverage of the label (0 to 255), row by row from the top
    @param width width of the label
    @param height height of the label
    @param color color of the text
    @return an image of the color (each channel truncated from c * 255), with
    the coverage as alpha, whose first row is the bottom row of the label
    */
    /// BORROW: `coverageRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static composeCoverageImage(
        coverageRef: ArrayLike<number>,
        width: number,
        height: number,
        color: ColorRgb,
    ): RGBAImageUncompressed {
        // Int8Array stores wrap as Java's (byte) casts do
        const r: number = Math.trunc(color.r() * 255.0);
        const g: number = Math.trunc(color.g() * 255.0);
        const b: number = Math.trunc(color.b() * 255.0);
        const rgba: Int8Array = new Int8Array(width * height * 4);

        for (let y: number = 0; y < height; y++) {
            for (let x: number = 0; x < width; x++) {
                const out: number = ((height - 1 - y) * width + x) * 4;
                rgba[out] = r;
                rgba[out + 1] = g;
                rgba[out + 2] = b;
                rgba[out + 3] = coverageRef[y * width + x]!;
            }
        }
        /// OWN: returned to the caller
        const image: RGBAImageUncompressed = new RGBAImageUncompressed();
        image.setRawImage(width, height, rgba);
        return image;
    }
}
