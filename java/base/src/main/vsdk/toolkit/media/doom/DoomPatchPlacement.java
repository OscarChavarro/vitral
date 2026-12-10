package vsdk.toolkit.media.doom;

/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch (from PNAMES) and the texel of the texture where its
top left corner goes, which may be outside the texture
*/
public class DoomPatchPlacement
{
    private final String patchName;
    private final int originX;
    private final int originY;

    public DoomPatchPlacement()
    {
        this("", 0, 0);
    }

    public DoomPatchPlacement(String inPatchName, int inOriginX, int inOriginY)
    {
        patchName = inPatchName;
        originX = inOriginX;
        originY = inOriginY;
    }

    public String getPatchName()
    {
        return patchName;
    }

    public int getOriginX()
    {
        return originX;
    }

    public int getOriginY()
    {
        return originY;
    }
}
