#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/scene/csg/CsgExactQuadric.h"

TEST(CsgExactQuadricTest, IndependentRationalHomogeneousTransforms) {
    // Action / Assert
#include "csg_quadric_reference.inc"
}

TEST(CsgExactQuadricTest, RejectsUnrepresentableIntermediateAtomically) {
    // 1. Arrange
    const double local[10]={1,1,1,Double::MIN_VALUE,0,0,0,0,0,-1};
    double result[10]={11,12,13,14,15,16,17,18,19,20};

    // Action
    const BOOLEAN transformed = CsgExactQuadric::world(local,Matrix4x4d::identityMatrix(),result);

    // Assert
    EXPECT_FALSE(transformed);
    for (int i=0;i<10;++i) EXPECT_DOUBLE_EQ(11+i,result[i]);
}

VITRAL_TEST_MAIN()
