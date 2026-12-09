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
    java::ArrayList<DmxGusPatch> patches;

  public:
    explicit DmxGusPatchTable(const java::ArrayList<DmxGusPatch> &inPatches);

    int getCount() const;
    const DmxGusPatch &getPatch(int index) const;
    int find(int instrument) const;
};

inline DmxGusPatchTable::DmxGusPatchTable(const java::ArrayList<DmxGusPatch> &inPatches)
    : patches(inPatches)
{
}

inline int DmxGusPatchTable::getCount() const
{
    return static_cast<int>(patches.size());
}

inline const DmxGusPatch &DmxGusPatchTable::getPatch(int index) const
{
    return patches.get(index);
}

#endif
