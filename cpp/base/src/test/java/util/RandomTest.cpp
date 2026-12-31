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

TEST(RandomTest, given_aSeed_when_nextGaussian_then_theValuesOfJava)
{
    // Arrange
    java::Random random(42);
    java::Random other(-7);

    // Action, Assert: the logarithm can change the last bit
    EXPECT_DOUBLE_EQ(1.1419053154730547, random.nextGaussian());
    EXPECT_DOUBLE_EQ(0.9194079489827879, random.nextGaussian());
    EXPECT_DOUBLE_EQ(-0.9498666368908959, random.nextGaussian());
    // The second value of a pair does not stay after the change of the seed
    random.setSeed(42);
    EXPECT_DOUBLE_EQ(1.1419053154730547, random.nextGaussian());
    EXPECT_DOUBLE_EQ(-1.1860262593274535, other.nextGaussian());
    EXPECT_EQ(-2055186340, other.nextInt());
}

/// Near half of the numbers are not used with this bound
TEST(RandomTest, given_aBoundWithManyRejections_when_nextInt_then_theSumOfJava)
{
    java::Random random(5);
    long long sum = 0;
    for ( int i = 0; i < 1000; i++ ) {
        sum += random.nextInt((1 << 30) + 1);
    }
    EXPECT_EQ(534728330311LL, sum);
}

TEST(RandomTest, given_noSeed_when_constructing_then_theSequencesAreDifferent)
{
    java::Random first;
    java::Random second;
    int equal = 0;
    for ( int i = 0; i < 20; i++ ) {
        equal += first.nextInt() == second.nextInt() ? 1 : 0;
    }
    EXPECT_LT(equal, 20);
}
