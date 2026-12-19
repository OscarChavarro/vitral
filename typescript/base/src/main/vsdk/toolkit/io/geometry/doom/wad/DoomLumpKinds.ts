import { ArrayList } from "../../../../../../java/util/ArrayList.js";
import type { WadDirectory } from "./WadDirectory.js";

/**
What each lump of a WAD of Doom holds, from its name and its place in the directory, so that each one is read by its
reader: the maps (a lump named as the map, then the lumps of the map), the flats, sprites and patches of walls
between their markers (F_START and F_END, S_START and S_END, P_START and P_END, and the ones inside them as F1_START),
and the other lumps by their names: the ones that start with STCFN are the characters of the font of the messages, the
other ones that start with ST the pictures of the HUD (the status bar with its digits, keys and faces), and the ones
that start with M_, WI, END (but ENDOOM, a screen of text), AMMNUM or BRDR those of the GUI (the menus, the screens
between two maps, the ones of the end of the game, the small digits of the ammunition, and the border of the view when
it is smaller than the screen), and so are the title and the other screens of the game (GUI_SCREEN_NAMES). Any other
lump is taken as a picture too, in the format of the patches.
*/
export class DoomLumpKinds {
    public static readonly MARKER = 0;
    public static readonly MAP = 1;
    public static readonly MAP_DATA = 2;
    public static readonly PALETTE = 3;
    public static readonly COLOR_MAPS = 4;
    public static readonly TEXT_SCREEN = 5;
    public static readonly TEXTURE_DEFINITIONS = 6;
    public static readonly PATCH_NAMES = 7;
    public static readonly FLAT = 8;
    public static readonly SPRITE = 9;
    public static readonly WALL_PATCH = 10;
    public static readonly PICTURE = 11;
    public static readonly SOUND = 12;
    public static readonly PC_SPEAKER_SOUND = 13;
    public static readonly MUSIC = 14;
    public static readonly DEMO = 15;
    public static readonly INSTRUMENT_BANK = 16;
    public static readonly GUS_PATCHES = 17;
    public static readonly HUD_PICTURE = 18;
    public static readonly GUI_PICTURE = 19;
    public static readonly FONT_PICTURE = 20;
    public static readonly KINDS = 21;

    /// The lumps that follow the lump of a map
    private static readonly MAP_DATA_COUNT = 10;
    private static readonly MAP_DATA_NAMES: readonly string[] = [
        "THINGS",
        "LINEDEFS",
        "SIDEDEFS",
        "VERTEXES",
        "SEGS",
        "SSECTORS",
        "NODES",
        "SECTORS",
        "REJECT",
        "BLOCKMAP",
    ];
    /// The pictures of the whole screen that belong to the GUI
    private static readonly GUI_SCREEN_NAMES = [
        "TITLEPIC",
        "CREDIT",
        "HELP1",
        "INTERPIC",
        "VICTORY2",
        "PFUB1",
        "PFUB2",
    ];
    private static readonly KIND_NAMES: readonly string[] = [
        "marker",
        "map",
        "mapData",
        "palette",
        "colorMaps",
        "textScreen",
        "textureDefinitions",
        "patchNames",
        "flat",
        "sprite",
        "wallPatch",
        "picture",
        "sound",
        "pcSpeakerSound",
        "music",
        "demo",
        "instrumentBank",
        "gusPatches",
        "hudPicture",
        "guiPicture",
        "fontPicture",
    ];

    private static isDigit(c: string): boolean {
        return c >= "0" && c <= "9";
    }

    /**
    ExMy of Doom and MAPxx of Doom II
    */
    private static isMapName(name: string): boolean {
        if (name.length === 4 && name.charAt(0) === "E" && name.charAt(2) === "M") {
            return DoomLumpKinds.isDigit(name.charAt(1)) && DoomLumpKinds.isDigit(name.charAt(3));
        }
        return (
            name.length === 5 &&
            name.startsWith("MAP") &&
            DoomLumpKinds.isDigit(name.charAt(3)) &&
            DoomLumpKinds.isDigit(name.charAt(4))
        );
    }

    /**
    The lumps that follow the lump of a map
    */
    private static isMapData(name: string): boolean {
        for (let i = 0; i < DoomLumpKinds.MAP_DATA_COUNT; i++) {
            if (name === DoomLumpKinds.MAP_DATA_NAMES[i]) {
                return true;
            }
        }
        return false;
    }

    /**
    The kind of a lump outside the markers and the maps
    */
    private static kindByName(name: string): number {
        if (name === "PLAYPAL") {
            return DoomLumpKinds.PALETTE;
        }
        if (name === "COLORMAP") {
            return DoomLumpKinds.COLOR_MAPS;
        }
        if (name === "ENDOOM") {
            return DoomLumpKinds.TEXT_SCREEN;
        }
        if (name === "TEXTURE1" || name === "TEXTURE2") {
            return DoomLumpKinds.TEXTURE_DEFINITIONS;
        }
        if (name === "PNAMES") {
            return DoomLumpKinds.PATCH_NAMES;
        }
        if (name === "GENMIDI") {
            return DoomLumpKinds.INSTRUMENT_BANK;
        }
        if (name === "DMXGUS" || name === "DMXGUSC") {
            return DoomLumpKinds.GUS_PATCHES;
        }
        if (name.startsWith("DEMO")) {
            return DoomLumpKinds.DEMO;
        }
        if (name.startsWith("DS")) {
            return DoomLumpKinds.SOUND;
        }
        if (name.startsWith("DP")) {
            return DoomLumpKinds.PC_SPEAKER_SOUND;
        }
        if (name.startsWith("D_")) {
            return DoomLumpKinds.MUSIC;
        }
        if (name.startsWith("STCFN")) {
            return DoomLumpKinds.FONT_PICTURE;
        }
        if (name.startsWith("ST")) {
            return DoomLumpKinds.HUD_PICTURE;
        }
        if (
            name.startsWith("M_") ||
            name.startsWith("WI") ||
            name.startsWith("END") ||
            name.startsWith("AMMNUM") ||
            name.startsWith("BRDR") ||
            DoomLumpKinds.GUI_SCREEN_NAMES.includes(name)
        ) {
            return DoomLumpKinds.GUI_PICTURE;
        }
        return DoomLumpKinds.PICTURE;
    }

    /**
    The kind of each lump of the directory, in its order
    */
    public static classify(directory: WadDirectory): ArrayList<number> {
        const kinds = new ArrayList<number>();
        // The kind of the lumps between markers, and how many markers are open
        let sectionKind = DoomLumpKinds.PICTURE;
        let open = 0;
        let inMap = false;
        for (let i = 0; i < directory.getLumpCount(); i++) {
            const name = directory.getLump(i).getName();
            if (name.endsWith("_START")) {
                const section = name.charAt(0);
                if (open === 0) {
                    sectionKind =
                        section === "F"
                            ? DoomLumpKinds.FLAT
                            : section === "S"
                              ? DoomLumpKinds.SPRITE
                              : section === "P"
                                ? DoomLumpKinds.WALL_PATCH
                                : DoomLumpKinds.PICTURE;
                }
                open++;
                inMap = false;
                kinds.add(DoomLumpKinds.MARKER);
            } else if (name.endsWith("_END")) {
                open = open > 0 ? open - 1 : 0;
                kinds.add(DoomLumpKinds.MARKER);
            } else if (open > 0) {
                kinds.add(sectionKind);
            } else if (DoomLumpKinds.isMapName(name)) {
                inMap = true;
                kinds.add(DoomLumpKinds.MAP);
            } else if (inMap && DoomLumpKinds.isMapData(name)) {
                kinds.add(DoomLumpKinds.MAP_DATA);
            } else {
                inMap = false;
                kinds.add(DoomLumpKinds.kindByName(name));
            }
        }
        return kinds;
    }

    /**
    The name of a kind, as "flat" or "pcSpeakerSound"
    */
    public static getName(kind: number): string {
        return kind >= 0 && kind < DoomLumpKinds.KINDS ? DoomLumpKinds.KIND_NAMES[kind]! : "unknown";
    }
}
