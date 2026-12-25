import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { DoomPatchNames } from "../../../media/doom/DoomPatchNames.js";
import { DoomPatchPlacement } from "../../../media/doom/DoomPatchPlacement.js";
import { DoomTextureDefinition } from "../../../media/doom/DoomTextureDefinition.js";
import type { PersistenceElement } from "../../PersistenceElement.js";

/**
Reads the names of the patches (PNAMES: a count and names of 8 characters)
and the definitions of the wall textures (TEXTURE1, TEXTURE2: a count, the
offset of each texture, and the textures). A texture has a name, a flag of
masked, a width and a height, in Doom, Heretic and Hexen an unused int, a
count of patches and the patches: the origin, the index in PNAMES and, but
in Strife, two unused shorts. The format of Strife is recognized by the
sizes of the records, the distances between the offsets. Each field is read
on its own, inside the labels of the textures and the patches, whose texts
tell the index of each patch with its name in PNAMES. A lump that does not
follow the format throws IOException.
*/
export class DoomTextureDefinitionPersistence {
    // Sizes of the records: a texture without its patches, and a patch
    private static readonly DOOM_TEXTURE_SIZE = 22;
    private static readonly DOOM_PATCH_SIZE = 10;
    private static readonly STRIFE_TEXTURE_SIZE = 18;
    private static readonly STRIFE_PATCH_SIZE = 6;
    private static readonly COUNT_SIZE = 4;
    private static readonly OFFSET_SIZE = 4;
    private static readonly TEXTURE_NAME_SIZE = 8;

    private static readonly PATCH_NAMES_TYPE = "vsdk.toolkit.media.doom.DoomPatchNames";
    private static readonly NAMES_TYPE = "java.lang.String[]";
    private static readonly TEXTURES_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition[]";
    private static readonly TEXTURE_TYPE = "vsdk.toolkit.media.doom.DoomTextureDefinition";
    private static readonly OFFSETS_TYPE = "textureOffsets";
    private static readonly PLACEMENTS_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement[]";
    private static readonly PLACEMENT_TYPE = "vsdk.toolkit.media.doom.DoomPatchPlacement";
    private static readonly PATCH_INDEX_TYPE = "patchIndex";

    /**
    Whether the textures follow each other with the given sizes of records
    @param ends the offset of each texture but the first one and, optionally, the end of the last one
    */
    private static hasSizes(
        ends: ArrayList<number>,
        firstOffset: number,
        textureSize: number,
        patchSize: number,
    ): boolean {
        let offset = firstOffset;
        for (let i = 0; i < ends.size(); i++) {
            const patchesSize = ends.get(i) - offset - textureSize;
            if (patchesSize < 0 || patchesSize % patchSize !== 0) {
                return false;
            }
            offset = ends.get(i);
        }
        return true;
    }

    /**
    Whether the records of the textures have the sizes of Strife; those of Doom are taken when both ones fit
    */
    private static isStrife(offsets: ArrayList<number>, length: number): boolean {
        if (offsets.isEmpty()) {
            return false;
        }
        const self = DoomTextureDefinitionPersistence;
        const ends = new ArrayList<number>();
        for (let i = 1; i < offsets.size(); i++) {
            ends.add(offsets.get(i));
        }
        const first = offsets.get(0);
        if (!self.hasSizes(ends, first, self.STRIFE_TEXTURE_SIZE, self.STRIFE_PATCH_SIZE)) {
            return false;
        }
        if (!self.hasSizes(ends, first, self.DOOM_TEXTURE_SIZE, self.DOOM_PATCH_SIZE)) {
            return true;
        }
        // Both ones fit between the offsets: the end of the last texture, when nothing follows it, tells them apart
        ends.add(length);
        return (
            self.hasSizes(ends, first, self.STRIFE_TEXTURE_SIZE, self.STRIFE_PATCH_SIZE) &&
            !self.hasSizes(ends, first, self.DOOM_TEXTURE_SIZE, self.DOOM_PATCH_SIZE)
        );
    }

    private static fail(message: string): never {
        throw new IOException("DoomTextureDefinitionPersistence: " + message);
    }

    /**
    The table of PNAMES, field by field; throws IOException for a lump that has not the names that it counts
    */
    public static importPatchNames(input: PersistenceElement, length: number): DoomPatchNames {
        if (length < DoomTextureDefinitionPersistence.COUNT_SIZE) {
            throw new IOException("DoomTextureDefinitionPersistence: the lump has no count of patch names");
        }
        const patchNames = new DoomPatchNames();
        let valid = false;
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(DoomTextureDefinitionPersistence.PATCH_NAMES_TYPE, "patchNames");
        try {
            const patchCount = input.readUInt32LE();
            valid =
                patchCount <=
                Math.trunc((length - DoomTextureDefinitionPersistence.COUNT_SIZE) / DoomPatchNames.NAME_SIZE);
            if (valid) {
                /// BORROW: label of the persistence element; valid until its `endLabel`
                const namesLabelRef = input.startLabel(DoomTextureDefinitionPersistence.NAMES_TYPE, "names");
                for (let i = 0; i < patchCount; i++) {
                    const patchName = input.readFixedSizeAsciiString(DoomPatchNames.NAME_SIZE);
                    patchNames.add(patchName);
                }
                input.endLabel(namesLabelRef);
            }
        } catch (e) {
            if (!(e instanceof IOException)) {
                throw e;
            }
            throw new IOException("DoomTextureDefinitionPersistence: can not read the lump", e);
        } finally {
            input.endLabel(labelRef);
        }
        if (!valid) {
            throw new IOException("DoomTextureDefinitionPersistence: the count of patch names is not valid");
        }
        return patchNames;
    }

    /**
    The textures of a lump, field by field
    @param patchNames the table of PNAMES, which gives the names of the patches
    */
    public static importTextureDefinitions(
        input: PersistenceElement,
        length: number,
        patchNames: DoomPatchNames,
    ): ArrayList<DoomTextureDefinition> {
        const self = DoomTextureDefinitionPersistence;
        if (length < self.COUNT_SIZE) {
            self.fail("the lump has no count of textures");
        }
        const start = input.position();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const labelRef = input.startLabel(self.TEXTURES_TYPE, "textureDefinitions");
        try {
            const textureCount = input.readInt32LE();
            if (textureCount < 0 || textureCount > Math.trunc((length - self.COUNT_SIZE) / self.OFFSET_SIZE)) {
                self.fail("the count of textures is not valid");
            }
            const offsets = new ArrayList<number>();
            /// BORROW: label of the persistence element; valid until its `endLabel`
            const offsetsLabelRef = input.startLabel(self.OFFSETS_TYPE, "offsets");
            try {
                for (let i = 0; i < textureCount; i++) {
                    const offset = input.readInt32LE();
                    offsets.add(offset);
                }
            } finally {
                input.endLabel(offsetsLabelRef);
            }
            return self.importTextures(input, start, length, offsets, patchNames);
        } finally {
            input.endLabel(labelRef);
        }
    }

    /**
    @param start the position of the lump in the element
    @param offsets the position of each texture in the lump
    */
    private static importTextures(
        input: PersistenceElement,
        start: number,
        length: number,
        offsets: ArrayList<number>,
        patchNames: DoomPatchNames,
    ): ArrayList<DoomTextureDefinition> {
        const self = DoomTextureDefinitionPersistence;
        const strife = self.isStrife(offsets, length);
        const textureSize = strife ? self.STRIFE_TEXTURE_SIZE : self.DOOM_TEXTURE_SIZE;
        const textures = new ArrayList<DoomTextureDefinition>();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const texturesLabelRef = input.startLabel(self.TEXTURES_TYPE, "textures");
        try {
            for (let i = 0; i < offsets.size(); i++) {
                const offset = offsets.get(i);
                if (offset < 0 || offset > length - textureSize) {
                    self.fail("a texture is out of the lump");
                }
                if (input.position() !== start + offset) {
                    input.seek(start + offset);
                }
                /// BORROW: label of the persistence element; valid until its `endLabel`
                const textureLabelRef = input.startLabel(self.TEXTURE_TYPE, "texture");
                try {
                    textures.add(self.importTexture(input, length - offset - textureSize, strife, patchNames));
                } finally {
                    input.endLabel(textureLabelRef);
                }
            }
        } finally {
            input.endLabel(texturesLabelRef);
        }
        return textures;
    }

    /**
    @param room the bytes of the lump after the fields of the texture, where its patches are
    */
    private static importTexture(
        input: PersistenceElement,
        room: number,
        strife: boolean,
        patchNames: DoomPatchNames,
    ): DoomTextureDefinition {
        const self = DoomTextureDefinitionPersistence;
        const name = input.readFixedSizeAsciiString(self.TEXTURE_NAME_SIZE);
        // The flag of masked, which the engine does not use
        input.readInt32LE();
        const width = input.readInt16LE();
        const height = input.readInt16LE();
        if (!strife) {
            // The directory of the columns, which is not used
            input.readInt32LE();
        }
        const patchCount = input.readInt16LE();
        if (patchCount > Math.trunc(room / (strife ? self.STRIFE_PATCH_SIZE : self.DOOM_PATCH_SIZE))) {
            self.fail("a texture has patches out of the lump");
        }
        const patches = self.importPlacements(input, patchCount, strife, patchNames);
        return new DoomTextureDefinition(name, width, height, patches);
    }

    /**
    The patches of a texture. Each one is read here, inside its label, whose text is its name and its place
    */
    private static importPlacements(
        input: PersistenceElement,
        patchCount: number,
        strife: boolean,
        patchNames: DoomPatchNames,
    ): ArrayList<DoomPatchPlacement> {
        const self = DoomTextureDefinitionPersistence;
        const patches = new ArrayList<DoomPatchPlacement>();
        /// BORROW: label of the persistence element; valid until its `endLabel`
        const patchesLabelRef = input.startLabel(self.PLACEMENTS_TYPE, "patches");
        try {
            for (let i = 0; i < patchCount; i++) {
                /// BORROW: label of the persistence element; valid until its `endLabel`
                const patchLabelRef = input.startLabel(self.PLACEMENT_TYPE, "patch");
                try {
                    const originX = input.readInt16LE();
                    const originY = input.readInt16LE();
                    /// BORROW: label of the persistence element; valid until its `endLabel`
                    const indexLabelRef = input.startLabel(self.PATCH_INDEX_TYPE, "patchIndex");
                    const patchIndex = input.readInt16LE();
                    if (patchIndex < 0 || patchIndex >= patchNames.getCount()) {
                        self.fail("a texture refers to a patch that PNAMES has not");
                    }
                    const name = patchNames.getName(patchIndex);
                    indexLabelRef.setText(String(patchIndex) + ": " + name);
                    input.endLabel(indexLabelRef);
                    if (!strife) {
                        // The step direction and the color map, which are not used
                        input.readInt16LE();
                        input.readInt16LE();
                    }
                    patchLabelRef.setText(name + " at (" + String(originX) + ", " + String(originY) + ")");
                    patches.add(new DoomPatchPlacement(name, originX, originY, patchIndex));
                } finally {
                    input.endLabel(patchLabelRef);
                }
            }
        } finally {
            input.endLabel(patchesLabelRef);
        }
        return patches;
    }
}
