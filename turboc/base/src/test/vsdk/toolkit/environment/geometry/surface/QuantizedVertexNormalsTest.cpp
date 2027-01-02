#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/environment/geometry/surface/QuantizedVertexNormals.h"

/*
C++ counterpart of Java's `QuantizedVertexNormalsTest`.
*/
TEST(QuantizedVertexNormalsTest, given_theTable_when_read_then_eachNormalHasLengthOneAndIsDifferent)
{
    for ( int i = 0; i < QuantizedVertexNormals::COUNT; i++ ) {
        const Vector3Dd normal = QuantizedVertexNormals::get(i);
        EXPECT_NEAR(normal.length(), 1.0, 2.0e-6);
        for ( int j = 0; j < i; j++ ) {
            EXPECT_TRUE(normal.dotProduct(QuantizedVertexNormals::get(j)) < 0.999);
        }
    }
}

TEST(QuantizedVertexNormalsTest, given_indexesOfTheFiles_when_read_then_theyHaveTheirDirections)
{
    // The direction up, the first one and the last one
    EXPECT_EQ(QuantizedVertexNormals::get(5).z(), 1.0);
    EXPECT_EQ(QuantizedVertexNormals::get(0).x(), -0.525731);
    EXPECT_EQ(QuantizedVertexNormals::get(161).y(), -0.587785);
}

VITRAL_TEST_MAIN()
