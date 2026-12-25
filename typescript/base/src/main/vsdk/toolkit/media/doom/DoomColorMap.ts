import { RGBColorPalette } from "../palette/RGBColorPalette.js";

/**
One light map of the Doom engine: the index of the palette that each of the 256 indexes of the palette becomes
under one level of light, or tinted (one of the maps of the COLORMAP lump).

Java's `byte[]` of indexes is a `Uint8Array` here, which removes the `& 0xFF`.
*/
export class DoomColorMap {
    private readonly indexes: Uint8Array;

    /**
    indexes has DoomColorMaps.COLORS indexes (unsigned bytes)
    */
    public constructor(inIndexes: Uint8Array) {
        this.indexes = inIndexes.slice();
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public getIndex(color: number): number {
        return this.indexes[color]!;
    }

    /**
    The palette that the map gives: its color i is the color of the palette
    at the index that the map gives to i, as the Doom engine draws a texel i
    under this light
    @param palette a palette of DoomColorMaps.COLORS colors (one of PLAYPAL)
    @return a new palette, of the same size
    */
    /// OWN (return): new object; the caller owns it
    public remap(palette: RGBColorPalette): RGBColorPalette {
        /// OWN: returned to the caller
        const remapped = new RGBColorPalette();
        remapped.init(this.indexes.length);
        for (let i = 0; i < this.indexes.length; i++) {
            const color = palette.getColorAt(this.getIndex(i))!;
            remapped.setColorAt(i, color.getR(), color.getG(), color.getB());
        }
        return remapped;
    }
}
