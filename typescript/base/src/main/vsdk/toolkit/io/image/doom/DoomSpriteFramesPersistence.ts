import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { DoomPicture } from "../../../media/doom/DoomPicture.js";
import { DoomSpriteFrames } from "../../../media/doom/DoomSpriteFrames.js";
import type { WadDirectory } from "../../geometry/doom/wad/WadDirectory.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomPicturePersistence } from "./DoomPicturePersistence.js";

/**
Reads, from the element that holds a whole WAD file, the frames of some sprites (DoomSpriteFrames): the pictures
between S_START and S_END (or SS_START and SS_END) whose names start with the name of one of the sprites. As in the
engine, the last lump of a name counts. A lump that can not be read throws IOException.
*/
export class DoomSpriteFramesPersistence {
    /**
    The frames of the sprites of the names (4 letters each: PISG)
    */
    /// OWN (return): new object; the caller owns it
    public static importSpriteFrames(
        wad: PersistenceElement,
        directory: WadDirectory,
        sprites: ArrayList<string>,
    ): DoomSpriteFrames {
        const names = new ArrayList<string>();
        const lumps = new ArrayList<number>();
        let inside = false;
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const name = directory.getLump(i).getName().toUpperCase();
            if (name === "S_START" || name === "SS_START") {
                inside = true;
                continue;
            }
            if (name === "S_END" || name === "SS_END") {
                inside = false;
                continue;
            }
            let wanted = false;
            for (let k = 0; inside && !wanted && k < sprites.size(); k++) {
                wanted = name.startsWith(sprites.get(k).toUpperCase());
            }
            if (!wanted) {
                continue;
            }
            // The last lump of a name
            let known = -1;
            for (let k = 0; k < names.size() && known < 0; k++) {
                known = names.get(k) === name ? k : -1;
            }
            if (known < 0) {
                names.add(name);
                lumps.add(i);
            } else {
                lumps.set(known, i);
            }
        }
        const pictures = new ArrayList<DoomPicture>();
        for (let k = 0; k < lumps.size(); k++) {
            const lump = directory.getLump(lumps.get(k));
            try {
                wad.seek(lump.getPosition());
            } catch (e) {
                if (e instanceof IOException) {
                    throw new IOException("DoomSpriteFramesPersistence: can not seek the lump " + lump.getName(), e);
                }
                throw e;
            }
            pictures.add(DoomPicturePersistence.importPicture(wad, lump.getSize()));
        }
        return new DoomSpriteFrames(names, pictures);
    }
}
