#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"

TEST(Matrix4x4fTest, ScaleOfAnySizeIsInvertible) {
    // 1. Arrange
    const float factors[] = {0.005f, 0.001f, 10000.0f};
    int k;
    int i;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const Matrix4x4f inverse =
            Matrix4x4f().scale(factors[k], factors[k], factors[k]).invert();

        // Assert
        for ( i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factors[k], 1.0, 1.0e-3);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-3);
    }
}

TEST(Matrix4x4fTest, SingularMatrixIsNotInvertible) {
    // 1. Arrange
    const Matrix4x4f flat = Matrix4x4f().scale(1.0f, 1.0f, 0.0f);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
}

VITRAL_TEST_MAIN()
