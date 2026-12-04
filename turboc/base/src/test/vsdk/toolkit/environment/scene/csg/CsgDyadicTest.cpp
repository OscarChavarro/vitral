#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "java/lang/Double.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"

TEST(CsgDyadicTest, PreservesExtremeTermsCancellationAndNonRepresentableProducts) {
    // 1. Arrange
    CsgDyadic a,b,c,d,product,rounded,sum,recovered;
    ASSERT_TRUE(CsgDyadic::fromDouble(0.1,a));
    ASSERT_TRUE(CsgDyadic::fromDouble(0.1,b));
    ASSERT_TRUE(CsgDyadic::fromDouble(0.01,rounded));

    // Action
    const BOOLEAN multiplied=CsgDyadic::multiply(a,b,product);

    // Assert
    ASSERT_TRUE(multiplied);
    EXPECT_FALSE(product.equals(rounded));

    // 1. Arrange
    ASSERT_TRUE(CsgDyadic::fromDouble(Double::MAX_VALUE,a));
    ASSERT_TRUE(CsgDyadic::fromDouble(Double::MIN_VALUE,b));

    // Action
    const BOOLEAN added=CsgDyadic::add(a,b,sum);
    const BOOLEAN subtracted=CsgDyadic::subtract(sum,a,recovered);

    // Assert
    ASSERT_TRUE(added);
    ASSERT_TRUE(subtracted);
    EXPECT_TRUE(recovered.equals(b));

    // 1. Arrange
    ASSERT_TRUE(CsgDyadic::fromDouble(-0.125,c));
    ASSERT_TRUE(CsgDyadic::fromDouble(0.75,d));
    CsgDyadic ab,ac,cd,lhs,bc,rhs,cancelled;

    // Action
    // The product distributes over the sum
    const BOOLEAN addedFactors=CsgDyadic::add(b,c,bc);
    const BOOLEAN multipliedSum=CsgDyadic::multiply(a,bc,lhs);
    const BOOLEAN multipliedFirst=CsgDyadic::multiply(a,b,ab);
    const BOOLEAN multipliedSecond=CsgDyadic::multiply(a,c,ac);
    const BOOLEAN addedProducts=CsgDyadic::add(ab,ac,rhs);
    // and equal products cancel
    const BOOLEAN multipliedCancelled=CsgDyadic::multiply(c,d,cd);
    const BOOLEAN subtractedItself=CsgDyadic::subtract(cd,cd,cancelled);

    // Assert
    ASSERT_TRUE(addedFactors);
    ASSERT_TRUE(multipliedSum);
    ASSERT_TRUE(multipliedFirst);
    ASSERT_TRUE(multipliedSecond);
    ASSERT_TRUE(addedProducts);
    EXPECT_TRUE(lhs.equals(rhs));
    ASSERT_TRUE(multipliedCancelled);
    ASSERT_TRUE(subtractedItself);
    EXPECT_EQ(0,cancelled.getSign());
}

TEST(CsgDyadicTest, IndependentRationalMultiProductFixtures) {
    // Action / Assert
#include "csg_dyadic_reference.inc"
}

TEST(CsgDyadicTest, CapacityAndRoundingFailuresAreAtomic) {
    // 1. Arrange
    int i;
    CsgDyadic high,one,sentinel,result;
    ASSERT_TRUE(CsgDyadic::fromDouble(2,high));
    ASSERT_TRUE(CsgDyadic::fromDouble(1,one));
    ASSERT_TRUE(CsgDyadic::fromDouble(17,sentinel));
    for (i =0;i<16;++i) ASSERT_TRUE(CsgDyadic::multiply(high,high,high));
    result=sentinel;

    // Action
    const BOOLEAN added=CsgDyadic::add(high,one,result);

    // Assert
    EXPECT_FALSE(added);
    EXPECT_TRUE(result.equals(sentinel));

    // 1. Arrange
    CsgDyadic dense,square;
    ASSERT_TRUE(CsgDyadic::fromDouble(2,high));
    for (i =0;i<14;++i) ASSERT_TRUE(CsgDyadic::multiply(high,high,high));
    ASSERT_TRUE(CsgDyadic::add(high,one,dense));
    ASSERT_TRUE(CsgDyadic::multiply(dense,dense,square));

    // Action
    const BOOLEAN multiplied=CsgDyadic::multiply(square,square,result);

    // Assert
    EXPECT_FALSE(multiplied);
    EXPECT_TRUE(result.equals(sentinel));

    // 1. Arrange
    const int original=fegetround();
    if (fesetround(FE_DOWNWARD)!=0) GTEST_SKIP();

    // Action
    const BOOLEAN success=CsgDyadic::fromDouble(1.25,result);
    fesetround(original);

    // Assert
    EXPECT_FALSE(success);
    EXPECT_TRUE(result.equals(sentinel));
}

VITRAL_TEST_MAIN()
