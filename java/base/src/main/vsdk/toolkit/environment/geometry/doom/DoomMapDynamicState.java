package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;

/**
The parts of a map of the Doom engine that change while it is played: the
heights of the floors and the ceilings of its sectors (in the fixed point
of the engine), their floor flats and their specials, the specials of its
lines and the textures of its sides.  It starts as the map is.  Each change
of a sector, or of the textures of one of its sides, counts in the version
of the sector, so that what is drawn of it can follow
*/
public class DoomMapDynamicState
{
    // The parts of a side
    public static final int UPPER = 0;
    public static final int MIDDLE = 1;
    public static final int LOWER = 2;

    private final ArrayList<Integer> floors;
    private final ArrayList<Integer> ceilings;
    private final ArrayList<String> floorFlats;
    private final ArrayList<Integer> sectorSpecials;
    private final ArrayList<Integer> versions;
    private final ArrayList<Integer> lineSpecials;
    // Three per side: upper, middle and lower
    private final ArrayList<String> textures;
    private final ArrayList<Integer> sideSectors;

    public DoomMapDynamicState(DoomMap map)
    {
        floors = new ArrayList<Integer>();
        ceilings = new ArrayList<Integer>();
        floorFlats = new ArrayList<String>();
        sectorSpecials = new ArrayList<Integer>();
        versions = new ArrayList<Integer>();
        lineSpecials = new ArrayList<Integer>();
        textures = new ArrayList<String>();
        sideSectors = new ArrayList<Integer>();
        for ( int i = 0; i < map.getSectors().size(); i++ ) {
            final DoomSector sector = map.getSectors().get(i);
            floors.add(sector.getFloorHeight() << FRACBITS);
            ceilings.add(sector.getCeilingHeight() << FRACBITS);
            floorFlats.add(sector.getFloorFlat());
            sectorSpecials.add(sector.getSpecial());
            versions.add(0);
        }
        for ( int i = 0; i < map.getLines().size(); i++ ) {
            lineSpecials.add(map.getLines().get(i).getSpecial());
        }
        for ( int i = 0; i < map.getLineSides().size(); i++ ) {
            final DoomLineSide side = map.getLineSides().get(i);
            textures.add(side.getUpperTexture());
            textures.add(side.getMiddleTexture());
            textures.add(side.getLowerTexture());
            sideSectors.add(side.getSector());
        }
    }

    private void markChanged(int sector)
    {
        if ( sector >= 0 && sector < versions.size() ) {
            versions.set(sector, versions.get(sector) + 1);
        }
    }

    public int getSectorCount()
    {
        return floors.size();
    }

    public int getFloorZ(int sector)
    {
        return floors.get(sector);
    }

    public int getCeilingZ(int sector)
    {
        return ceilings.get(sector);
    }

    public String getFloorFlat(int sector)
    {
        return floorFlats.get(sector);
    }

    public int getSectorSpecial(int sector)
    {
        return sectorSpecials.get(sector);
    }

    /**
    How many times the sector changed
    */
    public int getVersion(int sector)
    {
        return versions.get(sector);
    }

    public int getLineSpecial(int line)
    {
        return lineSpecials.get(line);
    }

    public String getTexture(int side, int part)
    {
        return textures.get(side * 3 + part);
    }

    public void setFloorZ(int sector, int z)
    {
        if ( floors.get(sector) != z ) {
            floors.set(sector, z);
            markChanged(sector);
        }
    }

    public void setCeilingZ(int sector, int z)
    {
        if ( ceilings.get(sector) != z ) {
            ceilings.set(sector, z);
            markChanged(sector);
        }
    }

    public void setFloorFlat(int sector, String flat)
    {
        if ( !floorFlats.get(sector).equals(flat) ) {
            floorFlats.set(sector, flat);
            markChanged(sector);
        }
    }

    public void setSectorSpecial(int sector, int special)
    {
        sectorSpecials.set(sector, special);
    }

    public void setLineSpecial(int line, int special)
    {
        lineSpecials.set(line, special);
    }

    public void setTexture(int side, int part, String texture)
    {
        if ( !textures.get(side * 3 + part).equals(texture) ) {
            textures.set(side * 3 + part, texture);
            markChanged(sideSectors.get(side));
        }
    }
}
