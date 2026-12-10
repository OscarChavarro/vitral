#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomLineBlockGrid.h"

TEST(DoomLineBlockGridTest, HeaderAndLists)
{
    // Arrange: 2 x 1 blocks at (-64, 32); both blocks share the list at word 6
    ArrayList<short> words;
    const short lump[] = { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 };
    for (long i = 0; i < 10; i++)
    {
        words.add(lump[i]);
    }
    const DoomLineBlockGrid blockMap(words);

    // Assert
    EXPECT_TRUE(blockMap.hasHeader());
    EXPECT_EQ(blockMap.getOrigin(), Vector2Di(-64, 32));
    EXPECT_EQ(blockMap.getColumns(), 2);
    EXPECT_EQ(blockMap.getRows(), 1);
    EXPECT_EQ(blockMap.getListOffset(0, 0), 6);
    EXPECT_EQ(blockMap.getListOffset(1, 0), 6);
    EXPECT_EQ(blockMap.getWords().get(7), 12);
    EXPECT_EQ(blockMap.getWords().get(9), DoomLineBlockGrid::LIST_END);
}

TEST(DoomLineBlockGridTest, EmptyLumpHasNoHeader)
{
    // Assert
    EXPECT_FALSE(DoomLineBlockGrid().hasHeader());
}

VITRAL_TEST_MAIN()
