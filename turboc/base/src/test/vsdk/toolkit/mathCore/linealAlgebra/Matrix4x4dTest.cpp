#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

TEST(Matrix4x4dTest, ScaleOfAnySizeIsInvertible) {
    // 1. Arrange
    const double factors[] = {0.005, 0.001, 10000.0};
    int k;
    int i;

    for ( k = 0; k < 3; k++ ) {
        // Action
        const Matrix4x4d inverse =
            Matrix4x4d().scale(factors[k], factors[k], factors[k]).invert();

        // Assert
        for ( i = 0; i < 3; i++ ) {
            EXPECT_NEAR(inverse.get(i, i) * factors[k], 1.0, 1.0e-9);
        }
        EXPECT_NEAR(inverse.get(3, 3), 1.0, 1.0e-9);
    }
}

TEST(Matrix4x4dTest, SingularMatrixIsNotInvertible) {
    // 1. Arrange
    const Matrix4x4d flat = Matrix4x4d().scale(1.0, 1.0, 0.0);

    // Action / Assert
    EXPECT_THROW(flat.invert(), VSDKFatalException);
}

VITRAL_TEST_MAIN()
