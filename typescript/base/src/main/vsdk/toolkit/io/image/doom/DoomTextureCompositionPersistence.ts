import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { HashMap } from "../../../../../java/util/HashMap.js";
import { DoomPicture } from "../../../media/doom/DoomPicture.js";
import { DoomTextureComposition } from "../../../media/doom/DoomTextureComposition.js";
import type { WadDirectory } from "../../geometry/doom/wad/WadDirectory.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomPicturePersistence } from "./DoomPicturePersistence.js";
import { DoomTextureDefinitionPersistence } from "./DoomTextureDefinitionPersistence.js";

/**
Port of `vsdk.toolkit.io.image.doom.DoomTextureCompositionPersistence`.

Reads, from the element that holds a whole WAD file, one wall texture with
the picture of each of its patches (DoomTextureComposition): its definition
in TEXTURE1 or TEXTURE2, the names of PNAMES and the lumps of the patches,
the last one of each name, as the engine finds them. A patch that is used
more than once is read once. A texture that the WAD has not, or a lump that
can not be read, throws IOException.
*/
export class DoomTextureCompositionPersistence {
    private constructor() {}

    private static seekLump(wad: PersistenceElement, directory: WadDirectory, name: string): number {
        const lump = directory.findLump(name);
        if (lump < 0) {
            throw new IOException("DoomTextureCompositionPersistence: the WAD has no lump " + name);
        }
        wad.seek(directory.getLump(lump).getPosition());
        return directory.getLump(lump).getSize();
    }

    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the lump of the definition, "TEXTURE1" or "TEXTURE2"
    @param texture the place of the texture in that lump
    */
    /// OWN (return): new object; the caller owns it
    public static importComposition(
        wad: PersistenceElement,
        directory: WadDirectory,
        lump: string,
        texture: number,
    ): DoomTextureComposition {
        const namesSize = DoomTextureCompositionPersistence.seekLump(wad, directory, "PNAMES");
        const patchNames = DoomTextureDefinitionPersistence.importPatchNames(wad, namesSize);
        const texturesSize = DoomTextureCompositionPersistence.seekLump(wad, directory, lump);
        const definitions = DoomTextureDefinitionPersistence.importTextureDefinitions(wad, texturesSize, patchNames);
        if (texture < 0 || texture >= definitions.size()) {
            throw new IOException("DoomTextureCompositionPersistence: " + lump + " has no texture " + texture);
        }
        const definition = definitions.get(texture);
        const read = new HashMap<string, DoomPicture>();
        const pictures = new ArrayList<DoomPicture>();
        for (let p = 0; p < definition.getPatches().size(); p++) {
            const name = definition.getPatches().get(p).getPatchName().toUpperCase();
            if (!read.containsKey(name)) {
                read.put(
                    name,
                    directory.findLump(name) < 0
                        ? new DoomPicture()
                        : DoomPicturePersistence.importPicture(
                              wad,
                              DoomTextureCompositionPersistence.seekLump(wad, directory, name),
                          ),
                );
            }
            pictures.add(read.get(name)!);
        }
        return new DoomTextureComposition(lump, texture, definition, pictures);
    }
}
