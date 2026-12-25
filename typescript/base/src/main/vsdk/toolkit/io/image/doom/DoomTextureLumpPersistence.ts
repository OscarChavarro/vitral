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
as the engine finds a patch. A sprite has the frames of its sprite seen from its angle (DoomTextureLump): for each
letter of the sprite, the lump of angle 0 or the one of that angle, the last one in the directory when a name is
repeated, as the engine replaces a sprite; a picture that is the second of its name (TROOA2A8 from the angle 8) is
mirrored, with its left offset taken from its right side. A picture of the HUD or the GUI and a
character of the font of the messages have only themselves. A lump that is none of these, or that can not be read,
throws IOException.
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
    /// OWN (return): new object; the caller owns it
    public static importTextureLump(wad: PersistenceElement, directory: WadDirectory, lump: number): DoomTextureLump {
        const kinds = DoomLumpKinds.classify(directory);
        const kind = lump >= 0 && lump < kinds.size() ? kinds.get(lump) : DoomLumpKinds.MARKER;
        if (kind === DoomLumpKinds.FLAT) {
            return DoomTextureLumpPersistence.importFlat(wad, directory, kinds, lump);
        }
        if (kind === DoomLumpKinds.WALL_PATCH) {
            return DoomTextureLumpPersistence.importWallPatch(wad, directory, lump);
        }
        if (kind === DoomLumpKinds.SPRITE) {
            return DoomTextureLumpPersistence.importSprite(wad, directory, kinds, lump);
        }
        if (kind === DoomLumpKinds.HUD_PICTURE) {
            return DoomTextureLumpPersistence.importStillTexture(wad, directory, lump, DoomTextureLump.HUD);
        }
        if (kind === DoomLumpKinds.GUI_PICTURE) {
            return DoomTextureLumpPersistence.importStillTexture(wad, directory, lump, DoomTextureLump.GUI);
        }
        if (kind === DoomLumpKinds.FONT_PICTURE) {
            return DoomTextureLumpPersistence.importStillTexture(wad, directory, lump, DoomTextureLump.FONT);
        }
        throw new IOException(
            "DoomTextureLumpPersistence: lump " +
                lump +
                " is not a picture of a texture, a sprite, the HUD, the GUI or a font",
        );
    }

    /**
    A texture without an animation: its only frame is the picture of the lump
    @param kind the kind of the DoomTextureLump
    */
    /// OWN (return): new object; the caller owns it
    private static importStillTexture(
        wad: PersistenceElement,
        directory: WadDirectory,
        lump: number,
        kind: number,
    ): DoomTextureLump {
        const name = directory.getLump(lump).getName();
        const names = new ArrayList<string>();
        names.add(name);
        const frames = new ArrayList<DoomPicture>();
        const flat = kind === DoomTextureLump.FLAT;
        frames.add(DoomTextureLumpPersistence.importPicture(wad, directory, lump, flat));
        return new DoomTextureLump(
            name,
            kind,
            directory.getLump(lump).getSize(),
            "",
            names,
            new ArrayList<string>(),
            frames,
            0,
        );
    }

    /// OWN (return): new object; the caller owns it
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
        /// BORROW: result of `DoomPictureAnimationRange.values`; valid in this function
        const rangesRef = DoomPictureAnimationRange.values();
        for (let r = 0; r < rangesRef.length; r++) {
            const range = rangesRef[r]!;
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
        return DoomTextureLumpPersistence.importStillTexture(wad, directory, lump, DoomTextureLump.FLAT);
    }

    /// OWN (return): new object; the caller owns it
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
        /// BORROW: result of `DoomPictureAnimationRange.values`; valid in this function
        const rangesRef = DoomPictureAnimationRange.values();
        for (let r = 0; r < rangesRef.length; r++) {
            const range = rangesRef[r]!;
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
        return DoomTextureLumpPersistence.importStillTexture(wad, directory, lump, DoomTextureLump.WALL_PATCH);
    }

    /**
    A patch of the walls with the patches at its place in each wall texture of an animation
    @param own the frame of the texture that has the patch
    @param place the place of the patch among the patches of that texture
    */
    /// OWN (return): new object; the caller owns it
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

    /**
    The angle of a pair of the name of a sprite (the digit after its letter), or -1 when it is not one
    */
    private static angleAt(name: string, place: number): number {
        if (name.length <= place + 1) {
            return -1;
        }
        const digit = name.charCodeAt(place + 1) - 48;
        return digit >= 0 && digit <= 8 ? digit : -1;
    }

    /// OWN (return): new object; the caller owns it
    private static importSprite(
        wad: PersistenceElement,
        directory: WadDirectory,
        kinds: ArrayList<number>,
        lump: number,
    ): DoomTextureLump {
        const self = DoomTextureLumpPersistence;
        const name = directory.getLump(lump).getName();
        const ownAngle = self.angleAt(name, 4);
        if (name.length < 6 || ownAngle < 0) {
            const names = new ArrayList<string>();
            names.add(name);
            const frames = new ArrayList<DoomPicture>();
            frames.add(self.importPicture(wad, directory, lump, false));
            const mirrored = new ArrayList<boolean>();
            mirrored.add(false);
            return new DoomTextureLump(
                name,
                DoomTextureLump.SPRITE,
                directory.getLump(lump).getSize(),
                "",
                names,
                new ArrayList<string>(),
                frames,
                0,
                0,
                mirrored,
            );
        }
        const sprite = name.substring(0, 4);
        const angle = ownAngle === 0 ? 1 : ownAngle;
        // For each letter, the lump drawn from the angle, and whether it is the second picture of its name
        const chosen = new Map<string, [number, boolean]>();
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const other = directory.getLump(i).getName();
            if (kinds.get(i) !== DoomLumpKinds.SPRITE || other.length < 6 || !other.startsWith(sprite)) {
                continue;
            }
            for (let place = 4; place + 1 < other.length && place <= 6; place += 2) {
                const otherAngle = self.angleAt(other, place);
                if (otherAngle === 0 || otherAngle === angle) {
                    chosen.set(other.charAt(place), [i, place === 6]);
                }
            }
        }
        chosen.set(name.charAt(4), [lump, false]);
        const names = new ArrayList<string>();
        const frames = new ArrayList<DoomPicture>();
        const mirrored = new ArrayList<boolean>();
        let own = 0;
        for (const letter of [...chosen.keys()].sort()) {
            const [frameLump, mirror] = chosen.get(letter)!;
            if (frameLump === lump && !mirror) {
                own = frames.size();
            }
            names.add(directory.getLump(frameLump).getName());
            const picture = self.importPicture(wad, directory, frameLump, false);
            frames.add(mirror ? self.mirrored(picture) : picture);
            mirrored.add(mirror);
        }
        return new DoomTextureLump(
            name,
            DoomTextureLump.SPRITE,
            directory.getLump(lump).getSize(),
            sprite,
            names,
            new ArrayList<string>(),
            frames,
            own,
            angle,
            mirrored,
        );
    }

    /**
    A picture mirrored from left to right, with its left offset taken from its right side
    */
    private static mirrored(picture: DoomPicture): DoomPicture {
        const width = picture.getWidth();
        const height = picture.getHeight();
        const indexes = new ArrayList<number>();
        const opaque = new ArrayList<number>();
        for (let y = 0; y < height; y++) {
            for (let x = width - 1; x >= 0; x--) {
                indexes.add(picture.getIndex(x, y));
                opaque.add(picture.isOpaque(x, y) ? 1 : 0);
            }
        }
        return new DoomPicture(width, height, width - picture.getLeftOffset(), picture.getTopOffset(), indexes, opaque);
    }
}
