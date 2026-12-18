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
    EXPECT_EQ(DoomLineBlockGrid().getBlockCount(), 0);
    EXPECT_EQ(DoomLineBlockGrid().getListStarts().size(), 0);
}

static DoomLineBlockGrid gridOf(const short *lump, long length)
{
    ArrayList<short> words;
    long i;

    for (i = 0; i < length; i++)
    {
        words.add(lump[i]);
    }
    return DoomLineBlockGrid(words);
}

/**
2 x 1 blocks at (0, 0): the list of the block 0 at word 6 (its head, the
lines 0 and 1) and the one of the block 1 at word 10 (its head and the line 1)
*/
static DoomLineBlockGrid twoBlocks()
{
    const short lump[] = { 0, 0, 2, 1, 6, 10, 0, 0, 1, -1, 0, 1, -1 };
    return gridOf(lump, 13);
}

/**
C++ port note: Java's `integers(int...)`, with the count of the values first
*/
static ArrayList<long> integers(long count, long a = 0, long b = 0, long c = 0)
{
    ArrayList<long> list;
    long values[3];
    long i;

    values[0] = a;
    values[1] = b;
    values[2] = c;
    for (i = 0; i < count; i++)
    {
        list.add(values[i]);
    }
    return list;
}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_blocksAsked_then_theirPlacesAndBoxesAreTheGrid)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_EQ(grid.getBlockCount(), 2);
    EXPECT_EQ(grid.getColumnOf(1), 1);
    EXPECT_EQ(grid.getRowOf(1), 0);
    EXPECT_EQ(grid.getListOffsetOf(1), 10);
    EXPECT_EQ(grid.getBlockBounds(1).getMinimum(), Vector2Di(128, 0));
    EXPECT_EQ(grid.getBlockBounds(1).getMaximum(), Vector2Di(256, 128));
    EXPECT_EQ(grid.getBounds().getMinimum(), Vector2Di(0, 0));
    EXPECT_EQ(grid.getBounds().getMaximum(), Vector2Di(256, 128));
}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_listsAsked_then_eachOneEndsAtItsEnd)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_TRUE(grid.getListStarts().equals(integers(2, 6, 10)));
    EXPECT_TRUE(grid.getListWords(6).equals(integers(3, 0, 0, 1)));
    EXPECT_TRUE(grid.getLines(0).equals(integers(2, 0, 1)));
    EXPECT_TRUE(grid.getLines(1).equals(integers(1, 1)));
    EXPECT_TRUE(grid.getBlocksOfList(0).equals(integers(1, 0)));
    EXPECT_TRUE(grid.getBlocksOfList(1).equals(integers(1, 1)));
    EXPECT_TRUE(grid.getBlocksOfList(2).equals(integers(0)));
    EXPECT_TRUE(grid.getLinesOf(integers(2, 0, 1)).equals(integers(2, 0, 1)));
}

TEST(DoomLineBlockGridTest, given_twoBlocks_when_listOfAWordAsked_then_itIsTheListThatHoldsIt)
{
    // Arrange
    const DoomLineBlockGrid grid = twoBlocks();

    // Assert
    EXPECT_EQ(grid.getListIndexOf(6), 0);
    EXPECT_EQ(grid.getListIndexOf(9), 0);
    EXPECT_EQ(grid.getListIndexOf(11), 1);
    EXPECT_EQ(grid.getListIndexOf(5), -1);
    EXPECT_EQ(grid.getListIndexOf(13), -1);
}

TEST(DoomLineBlockGridTest, given_sharedList_when_blocksOfItAsked_then_bothPointToIt)
{
    // Arrange
    const short lump[] = { -64, 32, 2, 1, 6, 6, 0, 12, 13, -1 };
    const DoomLineBlockGrid grid = gridOf(lump, 10);

    // Assert
    EXPECT_TRUE(grid.getBlocksOfList(0).equals(integers(2, 0, 1)));
    EXPECT_TRUE(grid.getLines(1).equals(integers(2, 12, 13)));
}

TEST(DoomLineBlockGridTest, given_truncatedLumps_when_read_then_onlyWhatTheyHoldIsUsed)
{
    // Arrange: 2 x 2 blocks with one offset; one list without its end
    const short oneOffsetLump[] = { 0, 0, 2, 2, 5 };
    const short noEndLump[] = { 0, 0, 1, 1, 5, 0, 3 };
    const DoomLineBlockGrid oneOffset = gridOf(oneOffsetLump, 5);
    const DoomLineBlockGrid noEnd = gridOf(noEndLump, 7);

    // Assert
    EXPECT_EQ(oneOffset.getBlockCount(), 1);
    EXPECT_EQ(oneOffset.getListStarts().size(), 0);
    EXPECT_TRUE(noEnd.getListStarts().equals(integers(1, 5)));
    EXPECT_TRUE(noEnd.getLines(0).equals(integers(1, 3)));
}

VITRAL_TEST_MAIN()
