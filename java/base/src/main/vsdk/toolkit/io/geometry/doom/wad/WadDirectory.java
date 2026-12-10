package vsdk.toolkit.io.geometry.doom.wad;

import java.util.ArrayList;

/**
The directory of a WAD file, the archive of the games of the Doom engine: its
type and its lumps, in the order of the file.
*/
public class WadDirectory
{
    // "IWAD" (the data of a game) or "PWAD" (a patch over it)
    private final String identification;
    private final ArrayList<WadLump> lumps;

    public WadDirectory()
    {
        this("", new ArrayList<WadLump>());
    }

    public WadDirectory(String inIdentification, ArrayList<WadLump> inLumps)
    {
        identification = inIdentification;
        lumps = new ArrayList<WadLump>(inLumps);
    }

    public String getIdentification()
    {
        return identification;
    }

    public int getLumpCount()
    {
        return lumps.size();
    }

    public WadLump getLump(int index)
    {
        return lumps.get(index);
    }

    /**
    The index of the last lump with the name, case ignored, as the games
    look for a lump: a later lump replaces an earlier one. -1 if none.
    */
    public int findLump(String name)
    {
        for ( int i = getLumpCount() - 1; i >= 0; i-- ) {
            if ( lumps.get(i).getName().equalsIgnoreCase(name) ) {
                return i;
            }
        }
        return -1;
    }
}
