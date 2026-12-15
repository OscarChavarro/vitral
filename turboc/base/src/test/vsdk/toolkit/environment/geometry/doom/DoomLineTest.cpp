#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomLine.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineFlag.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomLineSideIndex.h"

/*
C++ counterpart of Java's `DoomLineTest`.
*/

TEST(DoomLineTest, given_flags_when_asked_then_theBitsOfTheRecord)
{
    // Arrange: a secret door of two sides
    const DoomLine line(3, 4, 0x24, 1, 0, 0, 1);

    // Action / Assert
    EXPECT_TRUE(line.hasFlag(DoomLineFlag::TWO_SIDED));
    EXPECT_TRUE(line.hasFlag(DoomLineFlag::SECRET));
    EXPECT_FALSE(line.hasFlag(DoomLineFlag::BLOCKS));
    EXPECT_EQ(line.getFlags(),
              DoomLineFlag(DoomLineFlag::TWO_SIDED).getMask() | DoomLineFlag(DoomLineFlag::SECRET).getMask());
}

TEST(DoomLineTest, given_flag_when_asked_then_itsBit)
{
    // Action / Assert
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::BLOCKS).getMask(), 1);
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::BLOCKS_MONSTERS).getMask(), 2);
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::TWO_SIDED).getMask(), 4);
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::UPPER_TEXTURE_UNPEGGED).getMask(), 8);
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::LOWER_TEXTURE_UNPEGGED).getMask(), 16);
    EXPECT_EQ(DoomLineFlag(DoomLineFlag::SECRET).getMask(), 32);
}

TEST(DoomLineTest, given_lineOfOneSide_when_asked_then_onlyTheFrontOne)
{
    // Arrange
    const DoomLine line(0, 1, 1, 0, 0, 7, DoomLineSideIndex(DoomLineSideIndex::NO_SIDE).getIndex());

    // Action / Assert
    EXPECT_TRUE(line.hasFrontSide());
    EXPECT_TRUE(line.hasSide(0));
    EXPECT_FALSE(line.hasBackSide());
    EXPECT_FALSE(line.hasSide(1));
    EXPECT_EQ(line.getBackSide(), -1);
    EXPECT_FALSE(DoomLine().hasFrontSide());
}

VITRAL_TEST_MAIN()
