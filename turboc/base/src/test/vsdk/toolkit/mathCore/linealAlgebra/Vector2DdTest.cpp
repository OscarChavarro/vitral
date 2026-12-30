#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"

// The double precision operations of Vector2Dd that the radiosity clients
// use (the cases of cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Vector2DdTest.cpp)

TEST(Vector2DdTest, SubtractAndLengthSquared) {
    // 1. Arrange
    const Vector2Dd a(4.0, -1.0);
    const Vector2Dd b(1.0, 3.0);

    // Action
    const Vector2Dd d = a.subtract(b);

    // Assert
    EXPECT_EQ(d.x(), 3.0);
    EXPECT_EQ(d.y(), -4.0);
    EXPECT_EQ(d.lengthSquared(), 25.0);
}

VITRAL_TEST_MAIN()
