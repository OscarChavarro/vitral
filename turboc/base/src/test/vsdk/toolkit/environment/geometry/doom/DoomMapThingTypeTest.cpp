#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Di.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"

/*
C++ counterpart of Java's `DoomMapThingTypeTest`.
*/

TEST(DoomMapThingTypeTest, given_numbersOfTheThingsLump_when_typed_then_theTypeAndItsCategory)
{
    // Arrange
    const long numbers[9] = {1, 11, 14, 3001, 2035, 2012, 13, 34, 89};
    DoomMapThingType types[9];
    long i;

    // Action
    for ( i = 0; i < 9; i++ ) {
        types[i] = DoomMapThingType::of(numbers[i]);
    }

    // Assert
    EXPECT_TRUE(types[0] == DoomMapThingType::PLAYER_1_START);
    EXPECT_TRUE(types[1] == DoomMapThingType::DEATHMATCH_START);
    EXPECT_TRUE(types[2] == DoomMapThingType::TELEPORT_DESTINATION);
    EXPECT_TRUE(types[3] == DoomMapThingType::IMP);
    EXPECT_TRUE(types[4] == DoomMapThingType::BARREL);
    EXPECT_TRUE(types[5] == DoomMapThingType::MEDIKIT);
    EXPECT_TRUE(types[6] == DoomMapThingType::RED_KEYCARD);
    EXPECT_TRUE(types[7] == DoomMapThingType::CANDLE);
    EXPECT_TRUE(types[8] == DoomMapThingType::MONSTER_SPAWNER);
    EXPECT_TRUE(types[0].getCategory() == DoomMapThingCategory::PLAYER_START);
    EXPECT_TRUE(types[3].getCategory() == DoomMapThingCategory::MONSTER);
    EXPECT_TRUE(types[4].getCategory() == DoomMapThingCategory::OBSTACLE);
    EXPECT_TRUE(types[5].getCategory() == DoomMapThingCategory::HEALTH);
    EXPECT_TRUE(types[6].getCategory() == DoomMapThingCategory::KEY);
    EXPECT_TRUE(types[7].getCategory() == DoomMapThingCategory::DECORATION);
    EXPECT_TRUE(types[8].getCategory() == DoomMapThingCategory::GAME_CONTROL);
    EXPECT_EQ(DoomMapThingType(DoomMapThingType::IMP).getDoomEdNum(), 3001);
}

TEST(DoomMapThingTypeTest, given_numbersOfNoThingOfDoom_when_typed_then_unknown)
{
    // Arrange
    const DoomMapThing heretic(Vector2Di(0, 0), 0, 7001, 7);

    // Action
    const DoomMapThingType type = heretic.getThingType();

    // Assert
    EXPECT_TRUE(type == DoomMapThingType::UNKNOWN);
    EXPECT_TRUE(DoomMapThingType::of(-1) == DoomMapThingType::UNKNOWN);
    EXPECT_TRUE(DoomMapThingType::of(0) == DoomMapThingType::UNKNOWN);
    EXPECT_EQ(heretic.getType(), 7001);
}

TEST(DoomMapThingTypeTest, given_allTheTypes_when_numbered_then_noNumberIsRepeated)
{
    // Arrange
    TreeSet<long> numbers;
    long i;

    // Action
    for ( i = 0; i < DoomMapThingType::COUNT; i++ ) {
        numbers.add(DoomMapThingType((DoomMapThingType::Value)i).getDoomEdNum());
    }

    // Assert
    EXPECT_EQ(DoomMapThingType::COUNT, 124);
    EXPECT_EQ(numbers.size(), 124);
}

VITRAL_TEST_MAIN()
