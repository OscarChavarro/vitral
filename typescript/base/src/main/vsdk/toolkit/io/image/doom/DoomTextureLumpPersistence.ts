import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { HashMap } from "../../../../../java/util/HashMap.js";
import { DoomPicture } from "../../../media/doom/DoomPicture.js";
import type { DoomTextureDefinition } from "../../../media/doom/DoomTextureDefinition.js";
import { DoomPictureAnimationRange } from "../../../media/doom/DoomPictureAnimationRange.js";
import { DoomTextureLump } from "../../../media/doom/DoomTextureLump.js";
import { DoomLumpKinds } from "../../geometry/doom/wad/DoomLumpKinds.js";
import type { WadDirectory } from "../../geometry/doom/wad/WadDirectory.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomMapMediaPersistence } from "./DoomMapMediaPersistence.js";
import { DoomPicturePersistence } from "./DoomPicturePersistence.js";

/**
Port of `vsdk.toolkit.io.image.doom.DoomTextureLumpPersistence`.

Reads, from the element that holds a whole WAD file, a texture seen as its lump (DoomTextureLump): a flat or a patch of
the walls, as DoomLumpKinds tells them by their markers, with the frames of the animation of the engine it takes part
in (DoomPictureAnimationRange). The frames of an animation of the flats are the lumps from its first to its last flat
in the order of the directory, as DoomMapMediaPersistence takes them; those of an animation of the walls are the wall
textures from its first to its last in the order of TEXTURE1 and TEXTURE2, and a patch takes part in it when one of
them has it: its frames are then the patches at the same place of each of those textures, the last lump of each name,
as the engine finds a patch. A lump that is not a flat or a patch of the walls, or that can not be read, throws
IOException.
*/
export class DoomTextureLumpPersistence {
    private constructor() {}

    private static seekLump(wad: PersistenceElement, directory: WadDirectory, lump: number): number {
        try {
            wad.seek(directory.getLump(lump).getPosition());
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException(
                    "DoomTextureLumpPersistence: can not seek the lump " + directory.getLump(lump).getName(),
                    e,
                );
            }
            throw e;
        }
        return directory.getLump(lump).getSize();
    }

    /**
    The picture of a lump of a kind; an empty one for a lump that is not there
    */
    private static importPicture(
        wad: PersistenceElement,
        directory: WadDirectory,
        lump: number,
        flat: boolean,
    ): DoomPicture {
        if (lump < 0) {
            return new DoomPicture();
        }
        const size = DoomTextureLumpPersistence.seekLump(wad, directory, lump);
        return flat ? DoomPicturePersistence.importFlat(wad, size) : DoomPicturePersistence.importPicture(wad, size);
    }

    /**
    @param wad the element that holds the whole WAD file
    @param directory its directory
    @param lump the index of the lump in the directory
    */
    public static importTextureLump(wad: PersistenceElement, directory: WadDirectory, lump: number): DoomTextureLump {
        const kinds = DoomLumpKinds.classify(directory);
        const kind = lump >= 0 && lump < kinds.size() ? kinds.get(lump) : DoomLumpKinds.MARKER;
        if (kind === DoomLumpKinds.FLAT) {
            return DoomTextureLumpPersistence.importFlat(wad, directory, kinds, lump);
        }
        if (kind === DoomLumpKinds.WALL_PATCH) {
            return DoomTextureLumpPersistence.importWallPatch(wad, directory, lump);
        }
        throw new IOException("DoomTextureLumpPersistence: lump " + lump + " is not a flat or a patch of the walls");
    }

    private static importFlat(
        wad: PersistenceElement,
        directory: WadDirectory,
        kinds: ArrayList<number>,
        lump: number,
    ): DoomTextureLump {
        const name = directory.getLump(lump).getName();
        const flatIndex = DoomMapMediaPersistence.indexFlats(directory);
        const names = new ArrayList<string>();
        const frames = new ArrayList<DoomPicture>();
        const ranges = DoomPictureAnimationRange.values();
        for (let r = 0; r < ranges.length; r++) {
            const range = ranges[r]!;
            const first = flatIndex.getOrDefault(range.getFirstName(), -1);
            const last = flatIndex.getOrDefault(range.getLastName(), -1);
            if (!range.isFlat() || first < 0 || last <= first || lump < first || lump > last) {
                continue;
            }
            let own = 0;
            for (let i = first; i <= last; i++) {
                if (kinds.get(i) !== DoomLumpKinds.FLAT) {
                    continue;
                }
                if (i === lump) {
                    own = frames.size();
                }
                names.add(directory.getLump(i).getName());
                frames.add(DoomTextureLumpPersistence.importPicture(wad, directory, i, true));
            }
            return new DoomTextureLump(
                name,
                DoomTextureLump.FLAT,
                directory.getLump(lump).getSize(),
                range.name(),
                names,
                new ArrayList<string>(),
                frames,
                own,
            );
        }
        names.add(name);
        frames.add(DoomTextureLumpPersistence.importPicture(wad, directory, lump, true));
        return new DoomTextureLump(
            name,
            DoomTextureLump.FLAT,
            directory.getLump(lump).getSize(),
            "",
            names,
            new ArrayList<string>(),
            frames,
            0,
        );
    }

    private static importWallPatch(wad: PersistenceElement, directory: WadDirectory, lump: number): DoomTextureLump {
        const name = directory.getLump(lump).getName();
        const definitions = DoomMapMediaPersistence.importDefinitions(wad, directory);
        const places = new HashMap<string, number>();
        for (let i = 0; i < definitions.size(); i++) {
            const definitionName = definitions.get(i).getName().toUpperCase();
            if (!places.containsKey(definitionName)) {
                places.put(definitionName, i);
            }
        }
        const ranges = DoomPictureAnimationRange.values();
        for (let r = 0; r < ranges.length; r++) {
            const range = ranges[r]!;
            const first = places.getOrDefault(range.getFirstName(), -1);
            const last = places.getOrDefault(range.getLastName(), -1);
            if (range.isFlat() || first < 0 || last <= first) {
                continue;
            }
            for (let i = first; i <= last; i++) {
                const patches = definitions.get(i).getPatches();
                for (let p = 0; p < patches.size(); p++) {
                    if (patches.get(p).getPatchName().toUpperCase() === name.toUpperCase()) {
                        return DoomTextureLumpPersistence.importWallAnimation(
                            wad,
                            directory,
                            lump,
                            range,
                            definitions,
                            first,
                            last,
                            i - first,
                            p,
                        );
                    }
                }
            }
        }
        const names = new ArrayList<string>();
        names.add(name);
        const frames = new ArrayList<DoomPicture>();
        frames.add(DoomTextureLumpPersistence.importPicture(wad, directory, lump, false));
        return new DoomTextureLump(
            name,
            DoomTextureLump.WALL_PATCH,
            directory.getLump(lump).getSize(),
            "",
            names,
            new ArrayList<string>(),
            frames,
            0,
        );
    }

    /**
    A patch of the walls with the patches at its place in each wall texture of an animation
    @param own the frame of the texture that has the patch
    @param place the place of the patch among the patches of that texture
    */
    private static importWallAnimation(
        wad: PersistenceElement,
        directory: WadDirectory,
        lump: number,
        range: DoomPictureAnimationRange,
        definitions: ArrayList<DoomTextureDefinition>,
        first: number,
        last: number,
        own: number,
        place: number,
    ): DoomTextureLump {
        const names = new ArrayList<string>();
        const textures = new ArrayList<string>();
        const frames = new ArrayList<DoomPicture>();
        for (let i = first; i <= last; i++) {
            const patches = definitions.get(i).getPatches();
            const patchName = place < patches.size() ? patches.get(place).getPatchName() : "";
            names.add(patchName);
            textures.add(definitions.get(i).getName());
            const frameLump = i - first === own ? lump : patchName.length === 0 ? -1 : directory.findLump(patchName);
            frames.add(DoomTextureLumpPersistence.importPicture(wad, directory, frameLump, false));
        }
        return new DoomTextureLump(
            directory.getLump(lump).getName(),
            DoomTextureLump.WALL_PATCH,
            directory.getLump(lump).getSize(),
            range.name(),
            names,
            textures,
            frames,
            own,
        );
    }
}
