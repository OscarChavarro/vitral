package vsdk.toolkit.media.music.synthesis;

import java.util.ArrayList;

/**
An instrument made of recorded sounds, one for each part of the keyboard: a patch of the Gravis UltraSound, for example.
*/
public final class SampledInstrument
{
    private final String name;
    private final ArrayList<SampledRegion> regions;

    /**
    @param inRegions at least one
    */
    public SampledInstrument(String inName, ArrayList<SampledRegion> inRegions)
    {
        name = inName;
        regions = inRegions;
    }

    public String getName()
    {
        return name;
    }

    public int getRegionCount()
    {
        return regions.size();
    }

    public SampledRegion getRegion(int index)
    {
        return regions.get(index);
    }

    /**
    The region of a key: the first one with its pitch, or else the one whose own pitch is the nearest
    */
    public SampledRegion getRegionOfKey(int key)
    {
        return regions.get(getRegionIndexOfKey(key));
    }

    public int getRegionIndexOfKey(int key)
    {
        int nearest = 0;
        for ( int i = 0; i < getRegionCount(); i++ ) {
            final SampledRegion region = regions.get(i);
            if ( key >= region.getLowPitch() && key <= region.getHighPitch() ) {
                return i;
            }
            if ( Math.abs(region.getRootPitch() - key) <
                Math.abs(regions.get(nearest).getRootPitch() - key) ) {
                nearest = i;
            }
        }
        return nearest;
    }
}
