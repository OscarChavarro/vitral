package vsdk.toolkit.media.music;

import java.util.ArrayList;

/**
The table of patches of the Gravis UltraSound of DMX (the DMXGUS lump), in the order of its lines
*/
public class DmxGusPatchTable
{
    private final ArrayList<DmxGusPatch> patches;

    public DmxGusPatchTable(ArrayList<DmxGusPatch> inPatches)
    {
        patches = new ArrayList<DmxGusPatch>(inPatches);
    }

    public int getCount()
    {
        return patches.size();
    }

    public DmxGusPatch getPatch(int index)
    {
        return patches.get(index);
    }

    /**
    The index of the first line of the instrument, or -1 when the table does not have it
    */
    public int find(int instrument)
    {
        for ( int i = 0; i < getCount(); i++ ) {
            if ( patches.get(i).getInstrument() == instrument ) {
                return i;
            }
        }
        return -1;
    }
}
