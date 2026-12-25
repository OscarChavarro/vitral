import { IOException } from "../../../../java/io/IOException.js";
import { VgaFont } from "../../media/font/VgaFont.js";
import type { PersistenceElement } from "../PersistenceElement.js";

/**
Port of `vsdk.toolkit.io.image.VgaFontPersistence`.

Reads the fonts of the text mode of the VGA in the raw format of its BIOS
(the files .F08, .F14, .F16 ...): the rows of the 256 glyphs, glyph
after glyph, one byte for each row, so that the height of the glyphs is the
length of the font over 256.
*/
export class VgaFontPersistence {
    public static readonly MAXIMUM_GLYPH_HEIGHT = 32;
    private static readonly FONT_TYPE = "vsdk.toolkit.media.font.VgaFont";

    private constructor() {}

    /**
    The font of the next length bytes. Throws IOException when length is not
    that of a font of 1 to MAXIMUM_GLYPH_HEIGHT rows, or the font can not be
    read.
    */
    /// OWN (return): new object; the caller owns it
    public static importFont(input: PersistenceElement, length: number): VgaFont {
        const glyphHeight = Math.trunc(length / VgaFont.GLYPHS);
        if (length % VgaFont.GLYPHS !== 0 || glyphHeight < 1 || glyphHeight > VgaFontPersistence.MAXIMUM_GLYPH_HEIGHT) {
            throw new IOException("VgaFontPersistence: " + length + " bytes are not a font");
        }
        const rows = new Uint8Array(length);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(VgaFontPersistence.FONT_TYPE, "font");
        try {
            input.readBytes(rows, 0, length);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            throw new IOException("VgaFontPersistence: can not read the font", e);
        } finally {
            input.endLabel(labelRef);
        }
        return new VgaFont(rows, glyphHeight);
    }
}
