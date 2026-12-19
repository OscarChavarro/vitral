package vsdk.toolkit.gui.viewer.doom;

/**
A wall texture of TEXTURE1 or TEXTURE2, and the patch of it the user points
to, as `DoomViewerElementPath` gives them.
*/
public final class DoomViewerTextureSelection
{
    private final String lump;
    private final int texture;
    private final int patch;

    /**
    @param lump the name of the lump, such as `"TEXTURE1"`
    @param texture the index of the texture in the lump
    @param patch the index of the selected patch in the texture, or -1 for none
    */
    public DoomViewerTextureSelection(String lump, int texture, int patch)
    {
        this.lump = lump;
        this.texture = texture;
        this.patch = patch;
    }

    public String getLump()
    {
        return lump;
    }

    public int getTexture()
    {
        return texture;
    }

    /** @return the index of the selected patch, or -1 for none */
    public int getPatch()
    {
        return patch;
    }
}
