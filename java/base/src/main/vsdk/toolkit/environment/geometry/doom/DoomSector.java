package vsdk.toolkit.environment.geometry.doom;

/**
A record of the SECTORS lump: a region of the map with a floor and a
ceiling. Heights are in map units and
the flats are named as in the WAD. The special and the tag are kept as
numbers; each game gives them a meaning.
*/
public class DoomSector
{
    private final int floorHeight;
    private final int ceilingHeight;
    private final String floorFlat;
    private final String ceilingFlat;
    private final int lightLevel;
    private final int special;
    private final int tag;

    public DoomSector()
    {
        this(0, 0, "", "", 0, 0, 0);
    }

    public DoomSector(int inFloorHeight, int inCeilingHeight, String inFloorFlat, String inCeilingFlat,
                      int inLightLevel, int inSpecial, int inTag)
    {
        floorHeight = inFloorHeight;
        ceilingHeight = inCeilingHeight;
        floorFlat = inFloorFlat;
        ceilingFlat = inCeilingFlat;
        lightLevel = inLightLevel;
        special = inSpecial;
        tag = inTag;
    }

    public int getFloorHeight()
    {
        return floorHeight;
    }

    public int getCeilingHeight()
    {
        return ceilingHeight;
    }

    public String getFloorFlat()
    {
        return floorFlat;
    }

    public String getCeilingFlat()
    {
        return ceilingFlat;
    }

    public int getLightLevel()
    {
        return lightLevel;
    }

    public int getSpecial()
    {
        return special;
    }

    public int getTag()
    {
        return tag;
    }
}
