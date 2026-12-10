#ifndef __VSDK_DOOM_SECTOR_MESHES__
#define __VSDK_DOOM_SECTOR_MESHES__

#include "java/util/ArrayList.txx"

class DoomMapDynamicState;

/**
The groups in which a renderer splits the meshes of the surfaces of a map,
so that it builds again only what changes: group 0 holds the sectors that do
not move, and each sector that may move has a group of its own (1, 2, ...).
It follows the versions of the sectors in a DoomMapDynamicState: a sector
that changes without a group of its own gets one.
*/
class DoomSectorMeshGroups
{
  private:
    // The group of each sector
    ArrayList<long> groupOf;
    long groupCount;
    // The version of each sector at the last update
    ArrayList<long> versions;

  public:
    /**
    A group for each sector that may move (the flags of movable, as the specials of a game say), at the versions of
    the state
    */
    DoomSectorMeshGroups(const DoomMapDynamicState &state, const ArrayList<BOOLEAN> &movable);

    long getGroupCount() const;
    long getGroupOf(long sector) const;
    /**
    Takes the versions of the state: adds to changed the sectors whose version
    changed since the last update, and returns true when one of them got a
    group of its own (then the surfaces of every group may have moved)
    */
    BOOLEAN update(const DoomMapDynamicState &state, ArrayList<long> &changed);
};

inline long DoomSectorMeshGroups::getGroupCount() const
{
    return groupCount;
}

inline long DoomSectorMeshGroups::getGroupOf(long sector) const
{
    return groupOf.get(sector);
}

#endif
