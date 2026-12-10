#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/doom/DoomSectorSightTable.h"

TEST(DoomSectorSightTableTest, BitOfEachPair)
{
    // Arrange: 3 sectors, 9 bits; pairs (0, 1) and (2, 2) rejected
    ArrayList<unsigned char> bytes;
    bytes.add(0x02);
    bytes.add(0x01);
    const DoomSectorSightTable reject(3, bytes);

    // Assert
    EXPECT_EQ(reject.getNeededBytes(), 2);
    EXPECT_TRUE(reject.isSightBlocked(0, 1));
    EXPECT_FALSE(reject.isSightBlocked(1, 0));
    EXPECT_TRUE(reject.isSightBlocked(2, 2));
    EXPECT_FALSE(reject.isSightBlocked(2, 1));
}

TEST(DoomSectorSightTableTest, ShortLumpDoesNotCoverEveryPair)
{
    // Arrange: 3 sectors need 2 bytes; the lump has 1
    ArrayList<unsigned char> bytes;
    bytes.add(0xff);
    const DoomSectorSightTable reject(3, bytes);

    // Assert
    EXPECT_TRUE(reject.covers(2, 1));
    EXPECT_FALSE(reject.covers(2, 2));
}

VITRAL_TEST_MAIN()
