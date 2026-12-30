#include <gtest/gtest.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic3DBuffer.h"

static void expectLine(const Calligraphic3DBuffer &buffer, int i, const Vector3Dd &first, const Vector3Dd &second)
{
    Vector3Dd p0;
    Vector3Dd p1;
    buffer.get3DLine(i, p0, p1);
    EXPECT_EQ(p0, first);
    EXPECT_EQ(p1, second);
}

TEST(Calligraphic3DBufferTest, given_lines_when_added_then_theyAreReadInOrder) {
    // 1. Arrange
    Calligraphic3DBuffer buffer;

    // Action
    buffer.add3DLine(Vector3Dd(1, 2, 3), Vector3Dd(4, 5, 6));
    buffer.add3DLine(7, 8, 9, 10, 11, 12);

    // Assert
    EXPECT_EQ(buffer.getNumLines(), 2);
    expectLine(buffer, 0, Vector3Dd(1, 2, 3), Vector3Dd(4, 5, 6));
    expectLine(buffer, 1, Vector3Dd(7, 8, 9), Vector3Dd(10, 11, 12));
}

TEST(Calligraphic3DBufferTest, given_usedBuffer_when_init_then_itIsEmptyAndReusable) {
    // 1. Arrange
    Calligraphic3DBuffer buffer;
    buffer.add3DLine(Vector3Dd(1, 2, 3), Vector3Dd(4, 5, 6));

    // Action
    buffer.init();
    const int linesAfterInit = buffer.getNumLines();
    buffer.add3DLine(7, 8, 9, 10, 11, 12);

    // Assert
    EXPECT_EQ(linesAfterInit, 0);
    EXPECT_EQ(buffer.getNumLines(), 1);
    expectLine(buffer, 0, Vector3Dd(7, 8, 9), Vector3Dd(10, 11, 12));
}
