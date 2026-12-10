package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;

/**
The groups in which a renderer splits the meshes of the surfaces of a map,
so that it builds again only what changes: group 0 holds the sectors that do
not move, and each sector that may move has a group of its own (1, 2, ...).
It follows the versions of the sectors in a DoomMapDynamicState: a sector
that changes without a group of its own gets one.
*/
public class DoomSectorMeshGroups
{
    // The group of each sector
    private final ArrayList<Integer> groupOf;
    private int groupCount;
    // The version of each sector at the last update
    private final ArrayList<Integer> versions;

    /**
    A group for each sector that may move (the flags of movable, as the specials of a game say), at the versions of
    the state
    */
    public DoomSectorMeshGroups(DoomMapDynamicState state, ArrayList<Boolean> movable)
    {
        groupOf = new ArrayList<Integer>();
        groupCount = 1;
        versions = new ArrayList<Integer>();
        for ( int i = 0; i < state.getSectorCount(); i++ ) {
            versions.add(state.getVersion(i));
            if ( i < movable.size() && movable.get(i) ) {
                groupOf.add(groupCount);
                groupCount++;
            }
            else {
                groupOf.add(0);
            }
        }
    }

    public int getGroupCount()
    {
        return groupCount;
    }

    public int getGroupOf(int sector)
    {
        return groupOf.get(sector);
    }

    /**
    Takes the versions of the state: adds to changed the sectors whose version
    changed since the last update, and returns true when one of them got a
    group of its own (then the surfaces of every group may have moved)
    */
    public boolean update(DoomMapDynamicState state, ArrayList<Integer> changed)
    {
        boolean regrouped = false;
        for ( int i = 0; i < state.getSectorCount(); i++ ) {
            if ( state.getVersion(i) == versions.get(i) ) {
                continue;
            }
            versions.set(i, state.getVersion(i));
            changed.add(i);
            if ( groupOf.get(i) == 0 ) {
                // A sector that was not expected to change
                groupOf.set(i, groupCount);
                groupCount++;
                regrouped = true;
            }
        }
        return regrouped;
    }
}
