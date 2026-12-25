import { IOException } from "../../../../../java/io/IOException.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { HashMap } from "../../../../../java/util/HashMap.js";
import type { DoomMap } from "../../../environment/geometry/doom/DoomMap.js";
import { DoomMapMedia } from "../../../media/doom/DoomMapMedia.js";
import { DoomPicture } from "../../../media/doom/DoomPicture.js";
import { DoomPictureAnimation } from "../../../media/doom/DoomPictureAnimation.js";
import { DoomPictureAnimationRange } from "../../../media/doom/DoomPictureAnimationRange.js";
import type { DoomTextureDefinition } from "../../../media/doom/DoomTextureDefinition.js";
import type { WadDirectory } from "../../geometry/doom/wad/WadDirectory.js";
import type { WadLump } from "../../geometry/doom/wad/WadLump.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { DoomPalettePersistence } from "./DoomPalettePersistence.js";
import { DoomPicturePersistence } from "./DoomPicturePersistence.js";
import { DoomTextureDefinitionPersistence } from "./DoomTextureDefinitionPersistence.js";

/**
Reads, from the element that holds a whole WAD file, the images that a map
shows (DoomMapMedia): the palette (PLAYPAL), the wall textures its sides
name, composed from their patches (PNAMES, TEXTURE1, TEXTURE2), the flats
its sectors name (lumps between F_START and F_END, or FF_START and FF_END),
but the flat of the sky, that is not drawn, and the sky texture of the map.
The textures that the map may show later (the other texture of each of its
switches) are given apart.
When the map shows a frame of an animation of the engine
(DoomPictureAnimationRange), all the frames of the animation are read.

As in the engine, the first definition of a texture counts, and a patch is
the last lump of its name. A lump that can not be read throws
IOException.
*/
export class DoomMapMediaPersistence {
    private static seekLump(wad: PersistenceElement, lump: WadLump): void {
        try {
            wad.seek(lump.getPosition());
        } catch (e) {
            if (e instanceof IOException) {
                throw new IOException("DoomMapMediaPersistence: can not seek the lump " + lump.getName(), e);
            }
            throw e;
        }
    }

    /**
    Adds the name, once, when it names something
    */
    private static addName(names: ArrayList<string>, name: string): void {
        if (name.length === 0 || name === "-") {
            return;
        }
        for (let i = 0; i < names.size(); i++) {
            if (names.get(i).toUpperCase() === name.toUpperCase()) {
                return;
            }
        }
        names.add(name);
    }

    /**
    The definitions of TEXTURE1 and then of TEXTURE2, when the WAD has them
    */
    public static importDefinitions(
        wad: PersistenceElement,
        directory: WadDirectory,
    ): ArrayList<DoomTextureDefinition> {
        const definitions = new ArrayList<DoomTextureDefinition>();
        const pnames = directory.findLump("PNAMES");
        if (pnames < 0) {
            return definitions;
        }
        DoomMapMediaPersistence.seekLump(wad, directory.getLump(pnames));
        const patchNames = DoomTextureDefinitionPersistence.importPatchNames(wad, directory.getLump(pnames).getSize());
        const lumps = ["TEXTURE1", "TEXTURE2"];
        for (let l = 0; l < 2; l++) {
            const index = directory.findLump(lumps[l]!);
            if (index < 0) {
                continue;
            }
            DoomMapMediaPersistence.seekLump(wad, directory.getLump(index));
            const some = DoomTextureDefinitionPersistence.importTextureDefinitions(
                wad,
                directory.getLump(index).getSize(),
                patchNames,
            );
            for (let i = 0; i < some.size(); i++) {
                definitions.add(some.get(i));
            }
        }
        return definitions;
    }

    /**
    The texture of the name, composed from its patches; empty when it is not defined
    */
    private static importTexture(
        wad: PersistenceElement,
        directory: WadDirectory,
        definitions: ArrayList<DoomTextureDefinition>,
        name: string,
    ): DoomPicture {
        for (let i = 0; i < definitions.size(); i++) {
            const definition = definitions.get(i);
            if (definition.getName().toUpperCase() !== name.toUpperCase()) {
                continue;
            }
            const pictures = new ArrayList<DoomPicture>();
            for (let p = 0; p < definition.getPatches().size(); p++) {
                const lump = directory.findLump(definition.getPatches().get(p).getPatchName());
                if (lump < 0) {
                    pictures.add(new DoomPicture());
                    continue;
                }
                DoomMapMediaPersistence.seekLump(wad, directory.getLump(lump));
                pictures.add(DoomPicturePersistence.importPicture(wad, directory.getLump(lump).getSize()));
            }
            return definition.compose(pictures);
        }
        return new DoomPicture();
    }

    /**
    The index of the last lump of each name, in upper case, between the markers of the flats: the flats of the
    directory, found in one pass
    */
    public static indexFlats(directory: WadDirectory): HashMap<string, number> {
        const flats = new HashMap<string, number>();
        let inside = false;
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const lumpName = directory.getLump(i).getName().toUpperCase();
            if (lumpName === "F_START" || lumpName === "FF_START") {
                inside = true;
            } else if (lumpName === "F_END" || lumpName === "FF_END") {
                inside = false;
            } else if (inside) {
                flats.put(lumpName, i);
            }
        }
        return flats;
    }

    /**
    The animation that takes the pictures from the first to the last in a list of names, with its names added to those
    of the map, when the map has one of them; a range that the WAD has not, or with a single picture, gives none
    @param first the place of the first picture in the names of the WAD, or -1
    @param last the place of the last picture in the names of the WAD, or -1
    */
    private static addAnimation(
        animations: ArrayList<DoomPictureAnimation>,
        flat: boolean,
        namesOfTheWad: ArrayList<string>,
        first: number,
        last: number,
        namesOfTheMap: ArrayList<string>,
    ): void {
        if (first < 0 || last <= first) {
            return;
        }
        const frames = new ArrayList<string>();
        for (let i = first; i <= last; i++) {
            frames.add(namesOfTheWad.get(i));
        }
        const animation = new DoomPictureAnimation(flat, frames, DoomPictureAnimationRange.TICS_PER_FRAME);
        let shown = false;
        for (let i = 0; i < namesOfTheMap.size() && !shown; i++) {
            shown = animation.indexOf(namesOfTheMap.get(i)) >= 0;
        }
        if (!shown) {
            return;
        }
        animations.add(animation);
        for (let i = 0; i < frames.size(); i++) {
            DoomMapMediaPersistence.addName(namesOfTheMap, frames.get(i));
        }
    }

    /**
    Adds the animations of the wall textures of the map, in the order of their definitions
    */
    private static addTextureAnimations(
        animations: ArrayList<DoomPictureAnimation>,
        definitions: ArrayList<DoomTextureDefinition>,
        textureNames: ArrayList<string>,
    ): void {
        const names = new ArrayList<string>();
        const places = new HashMap<string, number>();
        for (let i = 0; i < definitions.size(); i++) {
            const name = definitions.get(i).getName().toUpperCase();
            names.add(name);
            if (!places.containsKey(name)) {
                places.put(name, i);
            }
        }
        for (const range of DoomPictureAnimationRange.values()) {
            if (!range.isFlat()) {
                DoomMapMediaPersistence.addAnimation(
                    animations,
                    false,
                    names,
                    places.getOrDefault(range.getFirstName(), -1),
                    places.getOrDefault(range.getLastName(), -1),
                    textureNames,
                );
            }
        }
    }

    /**
    Adds the animations of the flats of the map, in the order of the directory
    */
    private static addFlatAnimations(
        animations: ArrayList<DoomPictureAnimation>,
        directory: WadDirectory,
        flatIndex: HashMap<string, number>,
        flatNames: ArrayList<string>,
    ): void {
        const names = new ArrayList<string>();
        for (let i = 0; i < directory.getLumpCount(); i++) {
            names.add(directory.getLump(i).getName());
        }
        for (const range of DoomPictureAnimationRange.values()) {
            if (range.isFlat()) {
                DoomMapMediaPersistence.addAnimation(
                    animations,
                    true,
                    names,
                    flatIndex.getOrDefault(range.getFirstName(), -1),
                    flatIndex.getOrDefault(range.getLastName(), -1),
                    flatNames,
                );
            }
        }
    }

    /**
    The media of the map, with the textures of its sides and, when they are
    given, the other textures (C++ has an overload without them)
    */
    /// OWN (return): new object; the caller owns it
    public static importMedia(
        wad: PersistenceElement,
        directory: WadDirectory,
        map: DoomMap,
        otherTextureNames: ArrayList<string> = new ArrayList<string>(),
    ): DoomMapMedia {
        const playpal = directory.findLump("PLAYPAL");
        if (playpal < 0) {
            throw new IOException("DoomMapMediaPersistence: the WAD has no PLAYPAL");
        }
        DoomMapMediaPersistence.seekLump(wad, directory.getLump(playpal));
        /// OWN: handed to the new `DoomMapMedia`
        const palette = DoomPalettePersistence.importPalette(wad, directory.getLump(playpal).getSize());
        const textureNames = new ArrayList<string>();
        for (let i = 0; i < map.getLineSides().size(); i++) {
            const side = map.getLineSides().get(i);
            DoomMapMediaPersistence.addName(textureNames, side.getUpperTexture());
            DoomMapMediaPersistence.addName(textureNames, side.getMiddleTexture());
            DoomMapMediaPersistence.addName(textureNames, side.getLowerTexture());
        }
        for (let i = 0; i < otherTextureNames.size(); i++) {
            DoomMapMediaPersistence.addName(textureNames, otherTextureNames.get(i));
        }
        const definitions = DoomMapMediaPersistence.importDefinitions(wad, directory);
        const animations = new ArrayList<DoomPictureAnimation>();
        DoomMapMediaPersistence.addTextureAnimations(animations, definitions, textureNames);
        const textures = new ArrayList<DoomPicture>();
        for (let i = 0; i < textureNames.size(); i++) {
            textures.add(DoomMapMediaPersistence.importTexture(wad, directory, definitions, textureNames.get(i)));
        }
        let flatNames = new ArrayList<string>();
        for (let i = 0; i < map.getSectors().size(); i++) {
            DoomMapMediaPersistence.addName(flatNames, map.getSectors().get(i).getFloorFlat());
            DoomMapMediaPersistence.addName(flatNames, map.getSectors().get(i).getCeilingFlat());
        }
        const drawnFlatNames = new ArrayList<string>();
        for (let i = 0; i < flatNames.size(); i++) {
            if (flatNames.get(i).toUpperCase() !== map.getSkyBackground().getFlat().toUpperCase()) {
                drawnFlatNames.add(flatNames.get(i));
            }
        }
        flatNames = drawnFlatNames;
        const flatIndex = DoomMapMediaPersistence.indexFlats(directory);
        DoomMapMediaPersistence.addFlatAnimations(animations, directory, flatIndex, flatNames);
        const flats = new ArrayList<DoomPicture>();
        for (let i = 0; i < flatNames.size(); i++) {
            const lump = flatIndex.getOrDefault(flatNames.get(i).toUpperCase(), -1);
            if (lump < 0) {
                flats.add(new DoomPicture());
                continue;
            }
            DoomMapMediaPersistence.seekLump(wad, directory.getLump(lump));
            flats.add(DoomPicturePersistence.importFlat(wad, directory.getLump(lump).getSize()));
        }
        const sky = DoomMapMediaPersistence.importTexture(
            wad,
            directory,
            definitions,
            map.getSkyBackground().getTexture(),
        );
        return new DoomMapMedia(palette, textureNames, textures, flatNames, flats, sky, animations);
    }
}
