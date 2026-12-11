/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerPaletteSelection`.

A palette of a lump of palettes (PLAYPAL), and the color of it the user
points to, as `DoomViewerElementPath` gives them.
*/
export class DoomViewerPaletteSelection {
    private readonly lump: string;
    private readonly palette: number;
    private readonly color: number;

    /**
    @param lump the name of the lump, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    @param color the index of the selected color, or -1 for none
    */
    public constructor(lump: string, palette: number, color: number) {
        this.lump = lump;
        this.palette = palette;
        this.color = color;
    }

    public getLump(): string {
        return this.lump;
    }

    public getPalette(): number {
        return this.palette;
    }

    /** @return the index of the selected color, or -1 for none */
    public getColor(): number {
        return this.color;
    }

    /** @return the name of the palette in a HUD, such as `"palette[0]"` */
    public getPaletteName(): string {
        return "palette[" + String(this.palette) + "]";
    }
}
