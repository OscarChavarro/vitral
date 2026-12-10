import { ArrayList } from "../../../../java/util/ArrayList.js";

/**
The light maps of the Doom engine (the COLORMAP lump): each one maps the 256 indexes of the palette to the indexes
of the same colors under less light, or tinted. Doom has 34: from full light (0) to darkness (31), the one of the
invulnerability (32) and a black one (33).
*/
export class DoomColorMaps {
    /// The colors that each map maps
    public static readonly COLORS = 256;

    private readonly indexes: ArrayList<number>;

    /**
    indexes has whole maps of COLORS indexes, one after the other
    */
    public constructor(inIndexes: ArrayList<number>) {
        this.indexes = new ArrayList<number>(inIndexes);
    }

    /**
    The number of maps
    */
    public getCount(): number {
        return Math.trunc(this.indexes.size() / DoomColorMaps.COLORS);
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public getIndex(map: number, color: number): number {
        return this.indexes.get(map * DoomColorMaps.COLORS + color);
    }
}
