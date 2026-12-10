import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomColorMaps } from "../../../media/doom/DoomColorMaps.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomLumpBytes } from "./DoomLumpBytes.js";

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
export class DoomColorMapPersistence {
    /**
    The maps of the lump. Throws IOException when the lump can not be read or has no
    whole map.
    */
    public static importColorMaps(input: PersistenceElement, length: number): DoomColorMaps {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomColorMapPersistence",
            "vsdk.toolkit.media.doom.DoomColorMaps",
            "colormap",
        );
        const size = Math.trunc(lump.size() / DoomColorMaps.COLORS) * DoomColorMaps.COLORS;
        if (size === 0) {
            lump.fail("no whole map");
        }
        const indexes = new ArrayList<number>(size);
        for (let i = 0; i < size; i++) {
            indexes.add(lump.readUnsignedByte(i));
        }
        return new DoomColorMaps(indexes);
    }
}
