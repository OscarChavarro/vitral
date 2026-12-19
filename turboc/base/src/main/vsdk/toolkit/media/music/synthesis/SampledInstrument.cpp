#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrument.h"

SampledInstrument::SampledInstrument(const String &inName, const ArrayList<SampledRegion> &inRegions)
    : name(inName), regions(inRegions)
{
}

long SampledInstrument::getRegionCount() const
{
    return regions.size();
}

const SampledRegion &SampledInstrument::getRegion(long index) const
{
    return regions.get(index);
}

const SampledRegion &SampledInstrument::getRegionOfKey(int key) const
{
    return regions.get(getRegionIndexOfKey(key));
}

int SampledInstrument::getRegionIndexOfKey(int key) const
{
    int nearest = 0;
    int i;

    for (i = 0; i < (int)getRegionCount(); i++)
    {
        const SampledRegion &region = regions.get(i);
        if (key >= region.getLowPitch() && key <= region.getHighPitch())
        {
            return i;
        }
        if (Math::abs(region.getRootPitch() - key) < Math::abs(regions.get(nearest).getRootPitch() - key))
        {
            nearest = i;
        }
    }
    return nearest;
}
