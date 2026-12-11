import { ArrayList } from "../../../../java/util/ArrayList.js";
import { DoomColorMap } from "./DoomColorMap.js";

/**
The light maps of the Doom engine (the COLORMAP lump): each one maps the 256 indexes of the palette to the indexes
of the same colors under less light, or tinted. Doom has 34: from full light (0) to darkness (31), the one of the
invulnerability (32) and a black one (33).

Java has two constructors: without arguments (the maps are given with add)
and from a list of indexes; here the list is optional.
*/
export class DoomColorMaps {
    /// The colors that each map maps
    public static readonly COLORS = 256;

    private readonly maps: ArrayList<DoomColorMap>;

    /**
    indexes has whole maps of COLORS indexes, one after the other; without
    it there are no maps, and they are given with add
    */
    public constructor(inIndexes?: ArrayList<number>) {
        this.maps = new ArrayList<DoomColorMap>();
        if (inIndexes === undefined) {
            return;
        }
        const map = new Uint8Array(DoomColorMaps.COLORS);
        for (let i = 0; i + DoomColorMaps.COLORS <= inIndexes.size(); i += DoomColorMaps.COLORS) {
            for (let color = 0; color < DoomColorMaps.COLORS; color++) {
                map[color] = inIndexes.get(i + color);
            }
            this.maps.add(new DoomColorMap(map));
        }
    }

    /**
    Adds a map after the others
    */
    public add(map: DoomColorMap): void {
        this.maps.add(map);
    }

    /**
    The number of maps
    */
    public getCount(): number {
        return this.maps.size();
    }

    /**
    The map of a level of light
    */
    public getMap(map: number): DoomColorMap {
        return this.maps.get(map);
    }

    /**
    The index of the palette that the map gives to the index color
    */
    public getIndex(map: number, color: number): number {
        return this.maps.get(map).getIndex(color);
    }
}
