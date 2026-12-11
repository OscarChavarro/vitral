import { DoomViewerPaletteSelection } from "./DoomViewerPaletteSelection.js";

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

A path that goes deeper than a color (its `red`, `green` or `blue`) selects
that color; any other path selects nothing.
*/
export class DoomViewerElementPath {
    public static readonly ROOT = "wad";
    private static readonly CONTENTS = "contents";
    private static readonly PALETTES_TYPE = "RGBColorPalette[]";
    private static readonly PALETTE = /^palette\[(\d{1,9})\]$/;
    private static readonly COLOR = /^color\[(\d{1,9})\]$/;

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
}
