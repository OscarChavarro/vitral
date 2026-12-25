import { IOException } from "../../../../../java/io/IOException.js";
import { DoomColorMap } from "../../../media/doom/DoomColorMap.js";
import { DoomColorMaps } from "../../../media/doom/DoomColorMaps.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Reads the light maps of the Doom engine (the COLORMAP lump): whole maps of 256 indexes, one after the other. The
bytes after the last whole map (the COLORMAP of Doom has none) are not read into the maps.
*/
export class DoomColorMapPersistence {
    private static readonly MAPS_TYPE = "vsdk.toolkit.media.doom.DoomColorMaps";
    private static readonly MAP_TYPE = "vsdk.toolkit.media.doom.DoomColorMap";

    private constructor() {}

    /**
    The maps of the lump. Throws IOException when the lump can not be read or has no
    whole map.
    */
    /// OWN (return): new object; the caller owns it
    public static importColorMaps(input: PersistenceElement, length: number): DoomColorMaps {
        const count = Math.trunc(length / DoomColorMaps.COLORS);
        if (count <= 0) {
            throw new IOException("DoomColorMapPersistence: no whole map");
        }
        /// OWN: returned to the caller
        const maps = new DoomColorMaps();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const mapsLabelRef = input.startLabel(DoomColorMapPersistence.MAPS_TYPE, "colorMaps");
        try {
            for (let k = 0; k < count; k++) {
                maps.add(DoomColorMapPersistence.importColorMap(input));
            }
        } finally {
            input.endLabel(mapsLabelRef);
        }
        return maps;
    }

    /**
    One map
    */
    private static importColorMap(input: PersistenceElement): DoomColorMap {
        const indexes = new Uint8Array(DoomColorMaps.COLORS);
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(DoomColorMapPersistence.MAP_TYPE, "colorMap");
        try {
            input.readBytes(indexes, 0, indexes.length);
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            throw new IOException("DoomColorMapPersistence: can not read the lump", e);
        } finally {
            input.endLabel(labelRef);
        }
        return new DoomColorMap(indexes);
    }
}
