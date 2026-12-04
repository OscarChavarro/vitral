#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBody.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyEvaluator.h"
#include "vsdk/toolkit/environment/scene/csg/CsgBodyOperand.h"
#include "vsdk/toolkit/environment/scene/csg/CsgOperation.h"

TEST(CsgBodyOperandTest, StructuralTraversalFollowsThePlacedGeometryOptIn) {
    // 1. Arrange
    SimpleBody plain;
    plain.setGeometry(new Sphere(1));
    CsgBody composed(CsgOperation::UNION, CsgBodyEvaluator::ROTH);
    CsgBodyOperand plainView(plain), composedView(composed);

    // Action
    const BOOLEAN plainBodySafe = plain.isStructuralTraversalSafe();
    const BOOLEAN plainViewSafe = plainView.isStructuralTraversalSafe();
    const BOOLEAN composedViewSafe = composedView.isStructuralTraversalSafe();

    // Assert
    EXPECT_TRUE(plainBodySafe);
    EXPECT_TRUE(plainViewSafe);
    EXPECT_FALSE(composedViewSafe);
}

VITRAL_TEST_MAIN()
