#include <gtest/gtest.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapTestRooms.h"

/*
C++ counterpart of Java's `DoomMapDynamicStateTest`: what the game changes in
the two rooms of DoomMapTest, and the versions which tell what to draw again.
*/
TEST(DoomMapDynamicStateTest, given_aMap_when_itsStateIsMade_then_itHasTheValuesOfTheMap)
{
    // 1. Arrange
    const DoomMap map = twoRooms();

    // Action
    const DoomMapDynamicState state(map);

    // Assert
    ASSERT_EQ(2, state.getSectorCount());
    EXPECT_EQ(-16 * FixedPointDefs::FRACUNIT, state.getFloorZ(1));
    EXPECT_EQ(96 * FixedPointDefs::FRACUNIT, state.getCeilingZ(1));
    EXPECT_STREQ("NUKAGE1", state.getFloorFlat(1).c_str());
    EXPECT_EQ(7, state.getSectorSpecial(1));
    EXPECT_EQ(0, state.getLineSpecial(0));
    EXPECT_STREQ("STEP1", state.getTexture(0, DoomMapDynamicState::LOWER).c_str());
}

TEST(DoomMapDynamicStateTest, given_aState_when_whatIsSeenChanges_then_onlyTheVersionOfItsSectorIncreases)
{
    // 1. Arrange
    DoomMapDynamicState state(twoRooms());
    const int first = state.getVersion(0);
    int versions[5];
    versions[0] = state.getVersion(1);

    // Action: the side 0 is of the sector 1
    state.setFloorZ(1, 0);
    versions[1] = state.getVersion(1);
    state.setCeilingZ(1, 64 * FixedPointDefs::FRACUNIT);
    versions[2] = state.getVersion(1);
    state.setFloorFlat(1, java::String("FLOOR4_8"));
    versions[3] = state.getVersion(1);
    state.setTexture(0, DoomMapDynamicState::MIDDLE, java::String("SW1BRCOM"));
    versions[4] = state.getVersion(1);

    // Assert
    for ( int i = 1; i < 5; i++ ) {
        EXPECT_GT(versions[i], versions[i - 1]) << i;
    }
    EXPECT_EQ(first, state.getVersion(0));
    EXPECT_EQ(0, state.getFloorZ(1));
    EXPECT_EQ(64 * FixedPointDefs::FRACUNIT, state.getCeilingZ(1));
    EXPECT_STREQ("FLOOR4_8", state.getFloorFlat(1).c_str());
    EXPECT_STREQ("SW1BRCOM", state.getTexture(0, DoomMapDynamicState::MIDDLE).c_str());
    EXPECT_STREQ("STEP1", state.getTexture(0, DoomMapDynamicState::LOWER).c_str());
}

TEST(DoomMapDynamicStateTest, given_aState_when_nothingSeenChanges_then_theVersionStays)
{
    // 1. Arrange
    DoomMapDynamicState state(twoRooms());
    const int version = state.getVersion(1);

    // Action
    state.setFloorZ(1, state.getFloorZ(1));
    state.setCeilingZ(1, state.getCeilingZ(1));
    state.setFloorFlat(1, java::String("NUKAGE1"));
    state.setTexture(0, DoomMapDynamicState::LOWER, java::String("STEP1"));
    state.setSectorSpecial(1, 9);
    state.setLineSpecial(0, 31);

    // Assert
    EXPECT_EQ(version, state.getVersion(1));
    EXPECT_EQ(9, state.getSectorSpecial(1));
    EXPECT_EQ(31, state.getLineSpecial(0));
}
