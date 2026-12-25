import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { RGBColorPalette } from "../../../media/palette/RGBColorPalette.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Reads the palettes of the Doom engine (PLAYPAL): palettes of 256 colors of 3
bytes (red, green, blue), one after the other. Doom has 14: the normal one,
and the tints of damage, of the items picked up and of the radiation suit.
*/
export class DoomPalettePersistence {
    public static readonly COLORS = 256;
    public static readonly PALETTE_SIZE = 3 * DoomPalettePersistence.COLORS;

    private static readonly PALETTES_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette[]";
    private static readonly PALETTE_TYPE = "vsdk.toolkit.media.palette.RGBColorPalette";
    private static readonly COLOR_TYPE = "vsdk.toolkit.media.image.RGBPixel";

    private constructor() {}

    /**
    The first palette; throws IOException for a lump shorter than a palette
    */
    /// OWN (return): new object; the caller owns it
    public static importPalette(input: PersistenceElement, length: number): RGBColorPalette {
        if (length < DoomPalettePersistence.PALETTE_SIZE) {
            throw new IOException("DoomPalettePersistence: the lump is shorter than a palette");
        }
        // A new palette has 256 gray levels
        /// OWN: returned to the caller
        const palette = new RGBColorPalette();
        palette.init(DoomPalettePersistence.COLORS);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(DoomPalettePersistence.PALETTE_TYPE, "palette");
        try {
            for (let i = 0; i < DoomPalettePersistence.COLORS; i++) {
                /// BORROW: label of the persistence element; valid until its `endLabel`
                const colorLabelRef = input.startLabel(DoomPalettePersistence.COLOR_TYPE, "color");
                const red = input.readUInt8();
                const green = input.readUInt8();
                const blue = input.readUInt8();
                input.endLabel(colorLabelRef);
                palette.setColorAt(i, red / 255.0, green / 255.0, blue / 255.0);
            }
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            throw new IOException("DoomPalettePersistence: can not read the lump", e);
        } finally {
            input.endLabel(labelRef);
        }
        return palette;
    }

    /**
    All the whole palettes of the lump; throws IOException for a lump shorter than a palette
    */
    public static importPalettes(input: PersistenceElement, length: number): ArrayList<RGBColorPalette> {
        const count = Math.trunc(length / DoomPalettePersistence.PALETTE_SIZE);
        if (count <= 0) {
            throw new IOException("DoomPalettePersistence: the lump is shorter than a palette");
        }
        const palettes = new ArrayList<RGBColorPalette>();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(DoomPalettePersistence.PALETTES_TYPE, "palettes");
        try {
            for (let k = 0; k < count; k++) {
                palettes.add(DoomPalettePersistence.importPalette(input, DoomPalettePersistence.PALETTE_SIZE));
            }
        } finally {
            input.endLabel(labelRef);
        }
        return palettes;
    }
}
