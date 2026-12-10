#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"

DoomSectorMeshGroups::DoomSectorMeshGroups(const DoomMapDynamicState &state, const ArrayList<BOOLEAN> &movable)
    : groupOf(), groupCount(1), versions()
{
    for (long i = 0; i < state.getSectorCount(); i++)
    {
        versions.add(state.getVersion(i));
        if (i < movable.size() && movable.get(i))
        {
            groupOf.add(groupCount);
            groupCount++;
        }
        else
        {
            groupOf.add(0);
        }
    }
}

BOOLEAN DoomSectorMeshGroups::update(const DoomMapDynamicState &state, ArrayList<long> &changed)
{
    BOOLEAN regrouped = FALSE;
    for (long i = 0; i < state.getSectorCount(); i++)
    {
        if (state.getVersion(i) == versions.get(i))
        {
            continue;
        }
        versions.set(i, state.getVersion(i));
        changed.add(i);
        if (groupOf.get(i) == 0)
        {
            // A sector that was not expected to change
            groupOf.set(i, groupCount);
            groupCount++;
            regrouped = TRUE;
        }
    }
    return regrouped;
}
