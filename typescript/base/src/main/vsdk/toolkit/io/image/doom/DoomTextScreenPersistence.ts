import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomTextScreen } from "../../../media/doom/DoomTextScreen.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomLumpBytes } from "./DoomLumpBytes.js";

/**
Reads the screens of the text mode of the Doom engine (ENDOOM, ENDTEXT, ENDSTRF): the character and the attribute of
each cell, row by row, as the memory of the text mode of the PC keeps them
*/
export class DoomTextScreenPersistence {
    /// The bytes of a screen: two for each cell
    public static readonly SIZE = 2 * DoomTextScreen.WIDTH * DoomTextScreen.HEIGHT;

    private constructor() {}

    /**
    The screen of the lump; the bytes after SIZE are not read into it. Throws
    IOException when the lump can not be read or is shorter than SIZE.
    */
    /// OWN (return): new object; the caller owns it
    public static importTextScreen(input: PersistenceElement, length: number): DoomTextScreen {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomTextScreenPersistence",
            "vsdk.toolkit.media.doom.DoomTextScreen",
            "textScreen",
        );
        if (lump.size() < DoomTextScreenPersistence.SIZE) {
            lump.fail("shorter than a screen");
        }
        const cells = new ArrayList<number>(DoomTextScreenPersistence.SIZE);
        for (let i = 0; i < DoomTextScreenPersistence.SIZE; i++) {
            cells.add(lump.readUnsignedByte(i));
        }
        return new DoomTextScreen(cells);
    }
}
