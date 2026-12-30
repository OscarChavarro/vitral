package vsdk.toolkit.environment.geometry.doom;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;

/**
A record of the SIDEDEFS lump: the face of a line towards one sector, with
the textures of its upper, lower and middle parts and the offset of those
textures, in map units. "-" names no texture, as in the WAD.
*/
public class DoomLineSide
{
    private final Vector2Di textureOffset;
    private final String upperTexture;
    private final String lowerTexture;
    private final String middleTexture;
    private final int sector;

    public DoomLineSide()
    {
        this(new Vector2Di(), "", "", "", 0);
    }

    public DoomLineSide(Vector2Di inTextureOffset, String inUpperTexture, String inLowerTexture,
                        String inMiddleTexture, int inSector)
    {
        textureOffset = inTextureOffset;
        upperTexture = inUpperTexture;
        lowerTexture = inLowerTexture;
        middleTexture = inMiddleTexture;
        sector = inSector;
    }

    public Vector2Di getTextureOffset()
    {
        return textureOffset;
    }

    public String getUpperTexture()
    {
        return upperTexture;
    }

    public String getLowerTexture()
    {
        return lowerTexture;
    }

    public String getMiddleTexture()
    {
        return middleTexture;
    }

    /**
    Index in DoomMap.getSectors()
    */
    public int getSector()
    {
        return sector;
    }
}
