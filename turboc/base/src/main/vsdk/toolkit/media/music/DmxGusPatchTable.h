#ifndef __VSDK_DMX_GUS_PATCH_TABLE__
#define __VSDK_DMX_GUS_PATCH_TABLE__

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/media/music/DmxGusPatch.h"

/**
The table of patches of the Gravis UltraSound of DMX (the DMXGUS lump), in the order of its lines
*/
class DmxGusPatchTable
{
  private:
    ArrayList<DmxGusPatch> patches;

  public:
    explicit DmxGusPatchTable(const ArrayList<DmxGusPatch> &inPatches);

    long getCount() const;
    const DmxGusPatch &getPatch(long index) const;
    long find(long instrument) const;
};

inline DmxGusPatchTable::DmxGusPatchTable(const ArrayList<DmxGusPatch> &inPatches)
    : patches(inPatches)
{
}

inline long DmxGusPatchTable::getCount() const
{
    return ((long)(patches.size()));
}

inline const DmxGusPatch &DmxGusPatchTable::getPatch(long index) const
{
    return patches.get(index);
}

#endif
