import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
Port of `vsdk.toolkit.media.doom.DoomTextScreen`.

A screen of the text mode of the PC, as the Doom engine shows it when it ends (the ENDOOM lump of Doom, ENDTEXT of
Heretic and Hexen, ENDSTRF of Strife): 25 rows of 80 cells, each one with a character of the code page 437 and an
attribute with the colors of the character and of its background, and the blink.
*/
export class DoomTextScreen {
    public static readonly WIDTH = 80;
    public static readonly HEIGHT = 25;

    // A character and its attribute for each cell, row by row (unsigned bytes)
    private readonly cells: ArrayList<number>;

    /**
    cells has the character and the attribute of each of the WIDTH * HEIGHT cells, row by row
    */
    public constructor(inCells: ArrayList<number>) {
        this.cells = new ArrayList<number>(inCells);
    }

    /**
    The character of the cell, in the code page 437
    */
    public getCharacter(x: number, y: number): number {
        return this.cells.get(2 * (y * DoomTextScreen.WIDTH + x));
    }

    /**
    The attribute of the cell: the color of the character in the low 4 bits, the color of the background in the next
    3 and the blink in the high one
    */
    public getAttribute(x: number, y: number): number {
        return this.cells.get(2 * (y * DoomTextScreen.WIDTH + x) + 1);
    }

    /**
    The color of the character, from 0 to 15 in the palette of the text mode
    */
    public getForeground(x: number, y: number): number {
        return this.getAttribute(x, y) & 0x0f;
    }

    /**
    The color of the background, from 0 to 7
    */
    public getBackground(x: number, y: number): number {
        return (this.getAttribute(x, y) >> 4) & 0x07;
    }

    public isBlinking(x: number, y: number): boolean {
        return (this.getAttribute(x, y) & 0x80) !== 0;
    }

    /**
    The character and the attribute of each cell, row by row, as the memory
    of the text mode of the PC keeps them (a VgaTextScreenDump)
    */
    public toBytes(): Uint8Array {
        const bytes = new Uint8Array(this.cells.size());
        for (let i = 0; i < bytes.length; i++) {
            bytes[i] = this.cells.get(i);
        }
        return bytes;
    }
}
