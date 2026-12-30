#include <gtest/gtest.h>
#include "vsdk/toolkit/common/Owned.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"

static void expectLine(const Calligraphic2DBuffer &buffer, int i, const Vector3Dd &first, const Vector3Dd &second)
{
    double x0;
    double y0;
    double x1;
    double y1;
    ASSERT_TRUE(buffer.get2DLine(i, x0, y0, x1, y1));
    EXPECT_EQ(Vector3Dd(x0, y0, 0), first);
    EXPECT_EQ(Vector3Dd(x1, y1, 0), second);
    EXPECT_EQ(take(buffer.get2DLinePoint0(i)), first);
    EXPECT_EQ(take(buffer.get2DLinePoint1(i)), second);
}

TEST(Calligraphic2DBufferTest, given_lines_when_added_then_theyAreReadInOrderWithoutDepth) {
    // 1. Arrange
    Calligraphic2DBuffer buffer;

    // Action
    buffer.add2DLine(Vector3Dd(1, 2, 3), Vector3Dd(4, 5, 6));
    buffer.add2DLine(7, 8, 10, 11);

    // Assert
    EXPECT_EQ(buffer.getNumLines(), 2);
    expectLine(buffer, 0, Vector3Dd(1, 2, 0), Vector3Dd(4, 5, 0));
    expectLine(buffer, 1, Vector3Dd(7, 8, 0), Vector3Dd(10, 11, 0));
}

TEST(Calligraphic2DBufferTest, given_usedBuffer_when_init_then_itIsEmptyAndReusable) {
    // 1. Arrange
    Calligraphic2DBuffer buffer;
    buffer.add2DLine(Vector3Dd(1, 2, 3), Vector3Dd(4, 5, 6));

    // Action
    buffer.init();
    const int linesAfterInit = buffer.getNumLines();
    buffer.add2DLine(7, 8, 10, 11);

    // Assert
    EXPECT_EQ(linesAfterInit, 0);
    EXPECT_EQ(buffer.getNumLines(), 1);
    expectLine(buffer, 0, Vector3Dd(7, 8, 0), Vector3Dd(10, 11, 0));
}
