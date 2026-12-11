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
}
