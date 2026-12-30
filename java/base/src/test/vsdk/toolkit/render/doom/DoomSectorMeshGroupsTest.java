package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Di;
import vsdk.toolkit.environment.geometry.doom.DoomBspLeaf;
import vsdk.toolkit.environment.geometry.doom.DoomBspLineSegment;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomLine;
import vsdk.toolkit.environment.geometry.doom.DoomLineBlockGrid;
import vsdk.toolkit.environment.geometry.doom.DoomLineSide;
import vsdk.toolkit.environment.geometry.doom.DoomMap;
import vsdk.toolkit.environment.geometry.doom.DoomMapDynamicState;
import vsdk.toolkit.environment.geometry.doom.DoomSector;
import vsdk.toolkit.environment.geometry.doom.DoomSectorReachRejectionTable;
import vsdk.toolkit.environment.geometry.doom.DoomSkyBackground;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;
import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACUNIT;

/**
The tests of DoomSectorMeshGroups, with their helpers.
*/
class DoomSectorMeshGroupsTest
{
    /**
    A map of four sectors and nothing else: the groups only look at the sectors
    */
    static DoomMap fourSectors()
    {
        ArrayList<DoomSector> sectors = new ArrayList<DoomSector>();
        for ( int i = 0; i < 4; i++ ) {
            sectors.add(new DoomSector(0, 128, "FLOOR4_8", "CEIL3_5", 160, 0, 0));
        }
        return new DoomMap("SECTORS", new DoomSkyBackground("F_SKY1", "SKY1"),
            new ArrayList<Vector2Di>(), sectors, new ArrayList<DoomLineSide>(), new ArrayList<DoomLine>(),
            new ArrayList<DoomBspLineSegment>(), new ArrayList<DoomBspLeaf>(),
            new ArrayList<DoomBspNode>(), new DoomLineBlockGrid(new ArrayList<Short>()),
            new DoomSectorReachRejectionTable(4, new ArrayList<Integer>()));
    }

    static ArrayList<Boolean> movable(boolean a, boolean b, boolean c, boolean d)
    {
        ArrayList<Boolean> flags = new ArrayList<Boolean>();
        flags.add(a);
        flags.add(b);
        flags.add(c);
        flags.add(d);
        return flags;
    }

    @Test
    void eachSectorThatMayMoveHasAGroupOfItsOwn()
    {
        // Arrange
        final DoomMap map = fourSectors();
        final DoomMapDynamicState state = new DoomMapDynamicState(map);

        // Action
        final DoomSectorMeshGroups groups = new DoomSectorMeshGroups(state, movable(false, true, false, true));

        // Assert: the static group, and the groups of the sectors 1 and 3
        expectEq(3, groups.getGroupCount());
        expectEq(0, groups.getGroupOf(0));
        expectEq(1, groups.getGroupOf(1));
        expectEq(0, groups.getGroupOf(2));
        expectEq(2, groups.getGroupOf(3));
    }

    @Test
    void anUpdateGivesTheSectorsThatChangedOnce()
    {
        // Arrange
        final DoomMap map = fourSectors();
        DoomMapDynamicState state = new DoomMapDynamicState(map);
        DoomSectorMeshGroups groups = new DoomSectorMeshGroups(state, movable(false, true, false, true));
        ArrayList<Integer> unchanged = new ArrayList<Integer>();
        ArrayList<Integer> changed = new ArrayList<Integer>();
        ArrayList<Integer> again = new ArrayList<Integer>();

        // Action
        final boolean before = groups.update(state, unchanged);
        state.setCeilingZ(3, 64 * FRACUNIT);
        final boolean moved = groups.update(state, changed);
        final boolean twice = groups.update(state, again);

        // Assert
        expectFalse(before);
        expectEq(0, unchanged.size());
        expectFalse(moved);
        expectEq(1, changed.size());
        expectEq(3, changed.get(0));
        expectFalse(twice);
        expectEq(0, again.size());
        expectEq(3, groups.getGroupCount());
    }

    @Test
    void aSectorThatChangesWithoutAGroupGetsOne()
    {
        // Arrange
        final DoomMap map = fourSectors();
        DoomMapDynamicState state = new DoomMapDynamicState(map);
        DoomSectorMeshGroups groups = new DoomSectorMeshGroups(state, movable(false, true, false, false));
        ArrayList<Integer> changed = new ArrayList<Integer>();

        // Action
        state.setFloorZ(2, 8 * FRACUNIT);
        final boolean regrouped = groups.update(state, changed);

        // Assert
        expectTrue(regrouped);
        expectEq(1, changed.size());
        expectEq(2, changed.get(0));
        expectEq(3, groups.getGroupCount());
        expectEq(2, groups.getGroupOf(2));
        expectEq(0, groups.getGroupOf(0));
    }
}
