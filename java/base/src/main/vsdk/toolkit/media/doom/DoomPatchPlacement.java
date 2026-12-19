package vsdk.toolkit.media.doom;

/**
A patch of a texture (a record of a texture of TEXTURE1 or TEXTURE2): the
name of the patch, its index in PNAMES, which gives the name, and the texel
of the texture where its top left corner goes, which may be outside the
texture
*/
public class DoomPatchPlacement
{
    private final String patchName;
    private final int originX;
    private final int originY;
    private final int patchIndex;

    public DoomPatchPlacement()
    {
        this("", 0, 0);
    }

    /**
    A placement whose patch is known only by its name
    */
    public DoomPatchPlacement(String inPatchName, int inOriginX, int inOriginY)
    {
        this(inPatchName, inOriginX, inOriginY, -1);
    }

    /**
    @param inPatchIndex the index of the patch in PNAMES, or -1 when it is not known
    */
    public DoomPatchPlacement(String inPatchName, int inOriginX, int inOriginY, int inPatchIndex)
    {
        patchIndex = inPatchIndex;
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

    /** @return the index of the patch in PNAMES, or -1 when it is not known */
    public int getPatchIndex()
    {
        return patchIndex;
    }
}
