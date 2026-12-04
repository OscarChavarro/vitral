#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"

TEST(JdkCollectionsApiTest, SwapExchangesTwoPositions)
{
    // 1. Arrange
    ArrayList<int> list;
    list.add(1);
    list.add(2);
    list.add(3);

    // Action
    Collections<int>::swap(list, 0, 2);

    // Assert
    EXPECT_EQ(3, list.get(0));
    EXPECT_EQ(1, list.get(2));
}

VITRAL_TEST_MAIN()
