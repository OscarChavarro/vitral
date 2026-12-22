import { IllegalArgumentException } from "../../../../java/lang/IllegalArgumentException.js";

/**
Port of `vsdk.toolkit.media.font.VgaFont`.

A font of the text mode of the VGA, as its BIOS keeps it: one glyph
for each of the 256 characters of the code page of the screen, each one
GLYPH_WIDTH pixels wide and of the same height, one byte for each row of a
glyph, its left pixel in the high bit.
*/
export class VgaFont {
    public static readonly GLYPHS = 256;
    public static readonly GLYPH_WIDTH = 8;

    private readonly rows: Uint8Array;
    private readonly glyphHeight: number;

    /**
    rows has the glyphHeight rows of each of the GLYPHS glyphs, from the top
    one, glyph after glyph
    */
    public constructor(inRows: Uint8Array, inGlyphHeight: number) {
        if (inGlyphHeight <= 0 || inRows.length !== VgaFont.GLYPHS * inGlyphHeight) {
            throw new IllegalArgumentException(
                "VgaFont: " +
                    inRows.length +
                    " bytes are not " +
                    VgaFont.GLYPHS +
                    " glyphs of " +
                    inGlyphHeight +
                    " rows",
            );
        }
        this.rows = inRows.slice();
        this.glyphHeight = inGlyphHeight;
    }

    public getGlyphHeight(): number {
        return this.glyphHeight;
    }

    /**
    The row y of the glyph of the character, from the top one: the bit 7 is
    its left pixel
    */
    public getRow(character: number, y: number): number {
        return this.rows[character * this.glyphHeight + y]!;
    }

    /**
    Tells whether the pixel of the column x and the row y of the glyph of the
    character is drawn with the color of the character
    */
    public isSet(character: number, x: number, y: number): boolean {
        return (this.getRow(character, y) & (0x80 >> x)) !== 0;
    }
}
