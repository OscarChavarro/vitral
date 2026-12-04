#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.h"

TEST(CsgExactArithmeticTest, ComparesDyadicProductsAndAffineEndpointsExactly) {
    // Action
    const BOOLEAN exactProduct = CsgExactArithmetic::equalProducts(0.5,6,3,1);
    const BOOLEAN roundedProduct = CsgExactArithmetic::equalProducts(0.1,0.1,0.01,1);
    const BOOLEAN denormalProduct = CsgExactArithmetic::equalProducts(Double::MIN_VALUE,2,Math::scalb(Double::MIN_VALUE,1),1);
    const BOOLEAN underflowedProduct = CsgExactArithmetic::equalProducts(Double::MIN_VALUE,0.5,0,1);
    const BOOLEAN overflowedProduct = CsgExactArithmetic::equalProducts(Double::MAX_VALUE,2,2,Double::MAX_VALUE);
    const BOOLEAN halvedProduct = CsgExactArithmetic::equalProducts(Double::MAX_VALUE,2,Double::MAX_VALUE,1);
    const BOOLEAN exactAffine = CsgExactArithmetic::equalAffine(2,3,-5,1,1,0);
    const BOOLEAN overflowedAffine = CsgExactArithmetic::equalAffine(1,Double::MAX_VALUE,1,1,Double::MAX_VALUE,0);
    const BOOLEAN nanProduct = CsgExactArithmetic::equalProducts(Double::NaN,1,1,1);

    // Assert
    EXPECT_TRUE(exactProduct);
    EXPECT_FALSE(roundedProduct);
    EXPECT_TRUE(denormalProduct);
    EXPECT_FALSE(underflowedProduct);
    EXPECT_TRUE(overflowedProduct);
    EXPECT_FALSE(halvedProduct);
    EXPECT_TRUE(exactAffine);
    EXPECT_FALSE(overflowedAffine);
    EXPECT_FALSE(nanProduct);
}

TEST(CsgExactArithmeticTest, IndependentExactRationalFixtures) {
    // Action / Assert
#include "csg_exact_reference.inc"
}

VITRAL_TEST_MAIN()
