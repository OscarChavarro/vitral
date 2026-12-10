import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomPatchPlacement } from "../../../media/doom/DoomPatchPlacement.js";
import { DoomTextureDefinition } from "../../../media/doom/DoomTextureDefinition.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomLumpBytes } from "./DoomLumpBytes.js";

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records. A lump that does not follow it throws
IOException.
*/
export class DoomTextureDefinitionPersistence {
    // Sizes of the records: a texture without its patches, and a patch
    private static readonly DOOM_TEXTURE_SIZE = 22;
    private static readonly DOOM_PATCH_SIZE = 10;
    private static readonly STRIFE_TEXTURE_SIZE = 18;
    private static readonly STRIFE_PATCH_SIZE = 6;

    /**
    Whether the textures follow each other with the given sizes of records
    */
    private static hasSizes(
        lump: DoomLumpBytes,
        count: number,
        textureSize: number,
        patchSize: number,
        countOffset: number,
    ): boolean {
        for (let i = 0; i + 1 < count; i++) {
            const position = lump.readInt(4 + 4 * i);
            const next = lump.readInt(4 + 4 * (i + 1));
            if (
                position < 0 ||
                position + countOffset + 2 > lump.size() ||
                next - position !== textureSize + patchSize * lump.readShort(position + countOffset)
            ) {
                return false;
            }
        }
        return true;
    }

    public static importPatchNames(input: PersistenceElement, length: number): ArrayList<string> {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomTextureDefinitionPersistence",
            "java.lang.String",
            "patch names",
        );
        const count = lump.readInt(0);
        if (count < 0 || 4 + 8 * count > lump.size()) {
            lump.fail("the count of patch names is not valid");
        }
        const names = new ArrayList<string>();
        for (let i = 0; i < count; i++) {
            names.add(lump.readName(4 + 8 * i));
        }
        return names;
    }

    public static importTextureDefinitions(
        input: PersistenceElement,
        length: number,
        patchNames: ArrayList<string>,
    ): ArrayList<DoomTextureDefinition> {
        const lump = new DoomLumpBytes(
            input,
            length,
            "DoomTextureDefinitionPersistence",
            "vsdk.toolkit.media.doom.DoomTextureDefinition",
            "textures",
        );
        const count = lump.readInt(0);
        if (count < 0 || 4 + 4 * count > lump.size()) {
            lump.fail("the count of textures is not valid");
        }
        // Doom, Heretic and Hexen have the count of patches at 20, Strife at 16
        const strife =
            !DoomTextureDefinitionPersistence.hasSizes(
                lump,
                count,
                DoomTextureDefinitionPersistence.DOOM_TEXTURE_SIZE,
                DoomTextureDefinitionPersistence.DOOM_PATCH_SIZE,
                20,
            ) &&
            DoomTextureDefinitionPersistence.hasSizes(
                lump,
                count,
                DoomTextureDefinitionPersistence.STRIFE_TEXTURE_SIZE,
                DoomTextureDefinitionPersistence.STRIFE_PATCH_SIZE,
                16,
            );
        const textureSize = strife
            ? DoomTextureDefinitionPersistence.STRIFE_TEXTURE_SIZE
            : DoomTextureDefinitionPersistence.DOOM_TEXTURE_SIZE;
        const patchSize = strife
            ? DoomTextureDefinitionPersistence.STRIFE_PATCH_SIZE
            : DoomTextureDefinitionPersistence.DOOM_PATCH_SIZE;
        const textures = new ArrayList<DoomTextureDefinition>();
        for (let i = 0; i < count; i++) {
            const position = lump.readInt(4 + 4 * i);
            const patchCount = lump.readShort(position + textureSize - 2);
            const patches = new ArrayList<DoomPatchPlacement>();
            for (let p = 0; p < patchCount; p++) {
                const record = position + textureSize + patchSize * p;
                const patch = lump.readShort(record + 4);
                if (patch < 0 || patch >= patchNames.size()) {
                    lump.fail("a texture refers to a patch that PNAMES has not");
                }
                patches.add(
                    new DoomPatchPlacement(patchNames.get(patch), lump.readShort(record), lump.readShort(record + 2)),
                );
            }
            textures.add(
                new DoomTextureDefinition(
                    lump.readName(position),
                    lump.readShort(position + 12),
                    lump.readShort(position + 14),
                    patches,
                ),
            );
        }
        return textures;
    }
}
