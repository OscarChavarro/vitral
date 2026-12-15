import { DoomViewerColorMapSelection } from "./DoomViewerColorMapSelection.js";
import { DoomViewerDemoSelection } from "./DoomViewerDemoSelection.js";
import { DoomViewerPaletteSelection } from "./DoomViewerPaletteSelection.js";
import { DoomViewerThingSelection } from "./DoomViewerThingSelection.js";
import { DoomViewerVertexSelection } from "./DoomViewerVertexSelection.js";

/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerElementPath`.

The element paths a viewer of the WAD files of the Doom engine understands
(see `GuiViewerController`), for the overlay that
`DoomWadPersistence.importWad` describes:

| Path (prefix) | Selection |
|---|---|
| `wad.contents.<lump>`, with type `RGBColorPalette[]` | the first palette of the lump |
| `wad.contents.<lump>.palette[k]` | the palette k of the lump |
| `wad.contents.<lump>.palette[k].color[i]` | the palette k, pointing to its color i |
| `wad.contents.<lump>`, with type `DoomColorMaps` | the first light map of the lump |
| `wad.contents.<lump>.colorMap[k]` | the light map k of the lump |
| `wad.contents.<lump>`, with type `DoomTextScreen` | the screen of text of the lump (ENDOOM) |
| `wad.contents.<lump>`, with type `DoomDemo` | the demo of the lump, playing (command -1) |
| `wad.contents.<lump>.commands`, with type `DoomTicCommand[]` | the demo of the lump, playing (command -1) |
| `wad.contents.<lump>.commands.command[k]` | the demo of the lump, stopped at its command k |
| `wad.contents.<map>.things`, with type `DoomMapThing[]` | all the things of the map (thing -1) |
| `wad.contents.<map>.things.thing[k]` | the thing k of the map |
| `wad.contents.<map>.vertices`, with type `Vector2Di[]` | all the vertices of the map (vertex -1) |
| `wad.contents.<map>.vertices.vertex[k]` | the vertex k of the map |

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color, one deeper than a light map selects the map, one deeper than a
command of a demo selects the command, and one deeper than a thing or a
vertex (its fields) selects the thing or the vertex; any other path selects
nothing.
lumpOf gives the lump of any path inside a lump, so that a viewer may keep
what it shows while the user selects other elements of the same lump.
*/
export class DoomViewerElementPath {
    public static readonly ROOT = "wad";
    public static readonly VERTEX_TYPE = "Vector2Di";
    private static readonly CONTENTS = "contents";
    private static readonly PALETTES_TYPE = "RGBColorPalette[]";
    private static readonly PALETTE = /^palette\[(\d{1,9})\]$/;
    private static readonly COLOR = /^color\[(\d{1,9})\]$/;
    private static readonly COLOR_MAPS_TYPE = "DoomColorMaps";
    private static readonly COLOR_MAP = /^colorMap\[(\d{1,9})\]$/;
    private static readonly TEXT_SCREEN_TYPE = "DoomTextScreen";
    private static readonly DEMO_TYPE = "DoomDemo";
    private static readonly COMMANDS = "commands";
    private static readonly COMMANDS_TYPE = "DoomTicCommand[]";
    private static readonly COMMAND = /^command\[(\d{1,9})\]$/;
    private static readonly THINGS = "things";
    private static readonly THINGS_TYPE = "DoomMapThing[]";
    private static readonly THING = /^thing\[(\d{1,9})\]$/;
    private static readonly VERTICES = "vertices";
    private static readonly VERTICES_TYPE = "Vector2Di[]";
    private static readonly VERTEX = /^vertex\[(\d{1,9})\]$/;

    private constructor() {}

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the palette the path names, or null when it names no palette
    */
    public static paletteOf(elementName: string, type: string): DoomViewerPaletteSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.PALETTES_TYPE ? new DoomViewerPaletteSelection(lump, 0, -1) : null;
        }
        const palette = self.PALETTE.exec(segments[3]!);
        if (palette === null) {
            return null;
        }
        const paletteIndex = Number(palette[1]);
        if (segments.length === 4) {
            return new DoomViewerPaletteSelection(lump, paletteIndex, -1);
        }
        const color = self.COLOR.exec(segments[4]!);
        if (color === null) {
            return null;
        }
        return new DoomViewerPaletteSelection(lump, paletteIndex, Number(color[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the light map the path names, or null when it names no light map
    */
    public static colorMapOf(elementName: string, type: string): DoomViewerColorMapSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.COLOR_MAPS_TYPE ? new DoomViewerColorMapSelection(lump, 0) : null;
        }
        const map = self.COLOR_MAP.exec(segments[3]!);
        return map === null ? null : new DoomViewerColorMapSelection(lump, Number(map[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the lump of the screen of text the path names, or null when it
    names no screen
    */
    public static textScreenOf(elementName: string, type: string): string | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length !== 3 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            type !== self.TEXT_SCREEN_TYPE
        ) {
            return null;
        }
        return segments[2]!;
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the demo the path names, or null when it names no demo
    */
    public static demoOf(elementName: string, type: string): DoomViewerDemoSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 3) {
            return type === self.DEMO_TYPE ? new DoomViewerDemoSelection(lump, -1) : null;
        }
        if (segments.length === 4) {
            return segments[3] === self.COMMANDS && type === self.COMMANDS_TYPE
                ? new DoomViewerDemoSelection(lump, -1)
                : null;
        }
        if (segments.length < 5 || segments[3] !== self.COMMANDS) {
            return null;
        }
        const command = self.COMMAND.exec(segments[4]!);
        return command === null ? null : new DoomViewerDemoSelection(lump, Number(command[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the things of a map the path names, or null when it names no thing
    */
    public static thingOf(elementName: string, type: string): DoomViewerThingSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[3] !== self.THINGS
        ) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.THINGS_TYPE ? new DoomViewerThingSelection(lump, -1) : null;
        }
        const thing = self.THING.exec(segments[4]!);
        return thing === null ? null : new DoomViewerThingSelection(lump, Number(thing[1]));
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @return the vertices of a map the path names, or null when it names no vertex
    */
    public static vertexOf(elementName: string, type: string): DoomViewerVertexSelection | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (
            segments.length < 4 ||
            segments[0] !== self.ROOT ||
            segments[1] !== self.CONTENTS ||
            segments[3] !== self.VERTICES
        ) {
            return null;
        }
        const lump = segments[2]!;
        if (segments.length === 4) {
            return type === self.VERTICES_TYPE ? new DoomViewerVertexSelection(lump, -1) : null;
        }
        const vertex = self.VERTEX.exec(segments[4]!);
        return vertex === null ? null : new DoomViewerVertexSelection(lump, Number(vertex[1]));
    }

    /**
    The converse of vertexOf, for a viewer that asks its host to select the vertex the user picked.
    @param lump the name of the lump of the map
    @param vertex the index of the vertex among the vertices of the map
    @return the element path of the vertex, whose type is VERTEX_TYPE
    */
    public static pathOfVertex(lump: string, vertex: number): string {
        const self = DoomViewerElementPath;
        return self.ROOT + "." + self.CONTENTS + "." + lump + "." + self.VERTICES + ".vertex[" + String(vertex) + "]";
    }

    /**
    @param elementName an element path
    @return the lump of a path inside a lump (`wad.contents.<lump>` or deeper),
    or null for any other path
    */
    public static lumpOf(elementName: string): string | null {
        const self = DoomViewerElementPath;
        const segments = elementName.split(".");
        if (segments.length < 3 || segments[0] !== self.ROOT || segments[1] !== self.CONTENTS) {
            return null;
        }
        return segments[2]!;
    }
}
