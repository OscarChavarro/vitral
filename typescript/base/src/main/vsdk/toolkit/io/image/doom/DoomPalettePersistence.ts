import { RGBColorPalette } from "../../../media/RGBColorPalette.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomLumpBytes } from "./DoomLumpBytes.js";

/**
Reads the palette of the Doom engine: the first of the palettes of PLAYPAL,
256 colors of 3 bytes (red, green, blue)
*/
export class DoomPalettePersistence {
    public static readonly COLORS = 256;
    public static readonly PALETTE_SIZE = 3 * DoomPalettePersistence.COLORS;

    /**
    The palette; throws IOException for a lump shorter than a palette
    */
    public static importPalette(input: PersistenceElement, length: number): RGBColorPalette {
        const lump = new DoomLumpBytes(
            input,
            length < DoomPalettePersistence.PALETTE_SIZE ? length : DoomPalettePersistence.PALETTE_SIZE,
            "DoomPalettePersistence",
            "vsdk.toolkit.media.RGBColorPalette",
            "palette",
        );
        if (lump.size() < DoomPalettePersistence.PALETTE_SIZE) {
            lump.fail("the lump is shorter than a palette");
        }
        // A new palette has 256 gray levels
        const palette = new RGBColorPalette();
        palette.init(DoomPalettePersistence.COLORS);
        for (let i = 0; i < DoomPalettePersistence.COLORS; i++) {
            palette.setColorAt(
                i,
                lump.readUnsignedByte(3 * i) / 255.0,
                lump.readUnsignedByte(3 * i + 1) / 255.0,
                lump.readUnsignedByte(3 * i + 2) / 255.0,
            );
        }
        return palette;
    }
}
