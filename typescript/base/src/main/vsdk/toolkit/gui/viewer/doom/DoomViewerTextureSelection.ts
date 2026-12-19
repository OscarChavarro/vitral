/**
Port of `vsdk.toolkit.gui.viewer.doom.DoomViewerTextureSelection`.

A wall texture of TEXTURE1 or TEXTURE2, and the patch of it the user points
to, as `DoomViewerElementPath` gives them.
*/
export class DoomViewerTextureSelection {
    private readonly lump: string;
    private readonly texture: number;
    private readonly patch: number;

    /**
    @param lump the name of the lump, such as `"TEXTURE1"`
    @param texture the index of the texture in the lump
    @param patch the index of the selected patch in the texture, or -1 for none
    */
    public constructor(lump: string, texture: number, patch: number) {
        this.lump = lump;
        this.texture = texture;
        this.patch = patch;
    }

    public getLump(): string {
        return this.lump;
    }

    public getTexture(): number {
        return this.texture;
    }

    /** @return the index of the selected patch, or -1 for none */
    public getPatch(): number {
        return this.patch;
    }
}
