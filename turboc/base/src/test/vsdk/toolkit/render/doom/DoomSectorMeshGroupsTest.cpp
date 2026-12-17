#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"

/**
The tests of DoomSectorMeshGroups, with their helpers.
*/
class DoomSectorMeshGroupsTest
{
  protected:
    /**
    A map of four sectors and nothing else: the groups only look at the sectors
    */
    static DoomMap fourSectors();

    static ArrayList<BOOLEAN> movable(BOOLEAN a, BOOLEAN b, BOOLEAN c, BOOLEAN d);
};

DoomMap DoomSectorMeshGroupsTest::fourSectors()
{
    ArrayList<DoomSector> sectors;
    for (long i = 0; i < 4; i++)
    {
        sectors.add(DoomSector(0, 128, String("FLOOR4_8"), String("CEIL3_5"), 160, 0, 0));
    }
    return DoomMap(String("SECTORS"), DoomSkyBackground(String("F_SKY1"), String("SKY1")),
                   ArrayList<Vector2Di>(), sectors, ArrayList<DoomLineSide>(), ArrayList<DoomLine>(),
                   ArrayList<DoomBspLineSegment>(), ArrayList<DoomBspLeaf>(),
                   ArrayList<DoomBspNode>(), DoomLineBlockGrid(ArrayList<short>()),
                   DoomSectorReachRejectionTable(4, ArrayList<unsigned char>()));
}

ArrayList<BOOLEAN> DoomSectorMeshGroupsTest::movable(BOOLEAN a, BOOLEAN b, BOOLEAN c, BOOLEAN d)
{
    ArrayList<BOOLEAN> flags;
    flags.add(a);
    flags.add(b);
    flags.add(c);
    flags.add(d);
    return flags;
}

TEST_F(DoomSectorMeshGroupsTest, EachSectorThatMayMoveHasAGroupOfItsOwn)
{
    // Arrange
    const DoomMap map = fourSectors();
    const DoomMapDynamicState state(map);

    // Action
    const DoomSectorMeshGroups groups(state, movable(FALSE, TRUE, FALSE, TRUE));

    // Assert: the static group, and the groups of the sectors 1 and 3
    EXPECT_EQ(3, groups.getGroupCount());
    EXPECT_EQ(0, groups.getGroupOf(0));
    EXPECT_EQ(1, groups.getGroupOf(1));
    EXPECT_EQ(0, groups.getGroupOf(2));
    EXPECT_EQ(2, groups.getGroupOf(3));
}

TEST_F(DoomSectorMeshGroupsTest, AnUpdateGivesTheSectorsThatChangedOnce)
{
    // Arrange
    const DoomMap map = fourSectors();
    DoomMapDynamicState state(map);
    DoomSectorMeshGroups groups(state, movable(FALSE, TRUE, FALSE, TRUE));
    ArrayList<long> unchanged;
    ArrayList<long> changed;
    ArrayList<long> again;

    // Action
    const BOOLEAN before = groups.update(state, unchanged);
    state.setCeilingZ(3, 64 * FixedPointDefs::FRACUNIT);
    const BOOLEAN moved = groups.update(state, changed);
    const BOOLEAN twice = groups.update(state, again);

    // Assert
    EXPECT_FALSE(before);
    EXPECT_EQ(0, unchanged.size());
    EXPECT_FALSE(moved);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(3, changed.get(0));
    EXPECT_FALSE(twice);
    EXPECT_EQ(0, again.size());
    EXPECT_EQ(3, groups.getGroupCount());
}

TEST_F(DoomSectorMeshGroupsTest, ASectorThatChangesWithoutAGroupGetsOne)
{
    // Arrange
    const DoomMap map = fourSectors();
    DoomMapDynamicState state(map);
    DoomSectorMeshGroups groups(state, movable(FALSE, TRUE, FALSE, FALSE));
    ArrayList<long> changed;

    // Action
    state.setFloorZ(2, 8 * FixedPointDefs::FRACUNIT);
    const BOOLEAN regrouped = groups.update(state, changed);

    // Assert
    EXPECT_TRUE(regrouped);
    ASSERT_EQ(1, changed.size());
    EXPECT_EQ(2, changed.get(0));
    EXPECT_EQ(3, groups.getGroupCount());
    EXPECT_EQ(2, groups.getGroupOf(2));
    EXPECT_EQ(0, groups.getGroupOf(0));
}

VITRAL_TEST_MAIN()
