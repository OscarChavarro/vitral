#include <gtest/gtest.h>
#include "java/lang/IllegalArgumentException.h"
#include "java/util/Random.h"

// The expected values are the ones that JDK 17 gives

TEST(RandomTest, given_aSeed_when_askingForValues_then_theyAreTheOnesOfJava)
{
    java::Random random(42);

    EXPECT_EQ(-1170105035, random.nextInt());
    EXPECT_EQ(3, random.nextInt(10));
    EXPECT_EQ(10, random.nextInt(16));
    EXPECT_EQ(51474442, random.nextInt(1 << 30));
    EXPECT_EQ(662969970, random.nextInt((1 << 30) + 1));
    EXPECT_EQ(0.9420735430282128, random.nextDouble());
    EXPECT_TRUE(random.nextBoolean());
}

TEST(RandomTest, given_aBoundThatIsNotPositive_when_askingForAValue_then_illegalArgumentException)
{
    java::Random random(1);

    EXPECT_THROW(random.nextInt(0), java::IllegalArgumentException);
    EXPECT_THROW(random.nextInt(-5), java::IllegalArgumentException);
    EXPECT_EQ(0, random.nextInt(1));
}
