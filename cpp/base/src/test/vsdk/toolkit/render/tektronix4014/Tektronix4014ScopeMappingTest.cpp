#include <gtest/gtest.h>

#include "java/lang/Double.h"
#include "java/util/Random.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"

TEST(Tektronix4014ScopeMappingTest, given_cornersOfTheSquare_when_mapped_then_areCenteredOnThePage)
{
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressX(-1.0), 488);
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressX(1.0), 3607);
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressY(-1.0), 0);
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressY(1.0), 3119);
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressX(0.0), 488 + 1560);
    // Out of the square, its side
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressX(-7.0), 488);
    EXPECT_EQ(Tektronix4014ScopeMapping::toAddressY(1.0e300), 3119);
}

TEST(Tektronix4014ScopeMappingTest, given_addresses_when_mappedToTheScopeAndBack_then_doNotChange)
{
    for ( int i = 0; i < Tektronix4014ScopeMapping::SQUARE_SIZE; i++ ) {
        int x = Tektronix4014ScopeMapping::SQUARE_LEFT + i;
        ASSERT_EQ(Tektronix4014ScopeMapping::toAddressX(Tektronix4014ScopeMapping::toScopeX(x)), x);
        ASSERT_EQ(Tektronix4014ScopeMapping::toAddressY(Tektronix4014ScopeMapping::toScopeY(i)), i);
    }
}

TEST(Tektronix4014ScopeMappingTest, given_addressesInTheMargins_when_mapped_then_areOutOfTheSquare)
{
    EXPECT_FALSE(Tektronix4014ScopeMapping::isInsideSquare(487, 100));
    EXPECT_TRUE(Tektronix4014ScopeMapping::isInsideSquare(488, 0));
    EXPECT_TRUE(Tektronix4014ScopeMapping::isInsideSquare(3607, 3119));
    EXPECT_FALSE(Tektronix4014ScopeMapping::isInsideSquare(3608, 100));
    EXPECT_LT(Tektronix4014ScopeMapping::toScopeX(100), -1.0);
    EXPECT_GT(Tektronix4014ScopeMapping::toScopeX(4000), 1.0);
}

TEST(Tektronix4014ScopeMappingTest, given_segments_when_clippedToTheSquare_then_remainsThePartInside)
{
    // Across two sides
    double across[4] = { -2.0, 0.5, 2.0, 0.5 };
    ASSERT_TRUE(Tektronix4014ScopeMapping::clipToSquare(across));
    EXPECT_DOUBLE_EQ(across[0], -1.0);
    EXPECT_DOUBLE_EQ(across[1], 0.5);
    EXPECT_DOUBLE_EQ(across[2], 1.0);
    EXPECT_DOUBLE_EQ(across[3], 0.5);

    // From the center through a corner
    double corner[4] = { 0.0, 0.0, 3.0, 3.0 };
    ASSERT_TRUE(Tektronix4014ScopeMapping::clipToSquare(corner));
    EXPECT_DOUBLE_EQ(corner[0], 0.0);
    EXPECT_DOUBLE_EQ(corner[2], 1.0);
    EXPECT_DOUBLE_EQ(corner[3], 1.0);

    // Near a corner, but out
    double outside[4] = { 0.0, 2.5, 2.5, 0.0 };
    EXPECT_FALSE(Tektronix4014ScopeMapping::clipToSquare(outside));
    double parallel[4] = { -0.5, 1.5, 0.5, 1.5 };
    EXPECT_FALSE(Tektronix4014ScopeMapping::clipToSquare(parallel));

    // A point
    double inside[4] = { 0.25, 0.25, 0.25, 0.25 };
    EXPECT_TRUE(Tektronix4014ScopeMapping::clipToSquare(inside));

    // Not finite
    double invalid[4] = { 0.0, java::Double::NaN, 0.0, 0.0 };
    EXPECT_FALSE(Tektronix4014ScopeMapping::clipToSquare(invalid));
}

TEST(Tektronix4014ScopeMappingTest, given_randomSegments_when_clipped_then_agreeWithSamplesOfTheSegment)
{
    java::Random random(1963);

    for ( int n = 0; n < 5000; n++ ) {
        double original[4];
        double clipped[4];
        for ( int i = 0; i < 4; i++ ) {
            original[i] = random.nextDouble() * 6.0 - 3.0;
            clipped[i] = original[i];
        }
        bool visible = Tektronix4014ScopeMapping::clipToSquare(clipped);
        double dx = original[2] - original[0];
        double dy = original[3] - original[1];
        double lengthSquared = dx * dx + dy * dy;

        for ( int i = 0; i <= 50; i++ ) {
            double t = i / 50.0;
            double x = original[0] + t * dx;
            double y = original[1] + t * dy;
            bool inside = x >= -1.0 && x <= 1.0 && y >= -1.0 && y <= 1.0;
            bool kept = false;
            if ( visible ) {
                double t0 = ((clipped[0] - original[0]) * dx + (clipped[1] - original[1]) * dy) / lengthSquared;
                double t1 = ((clipped[2] - original[0]) * dx + (clipped[3] - original[1]) * dy) / lengthSquared;
                kept = t >= t0 - 1.0e-9 && t <= t1 + 1.0e-9;
            }
            ASSERT_EQ(kept, inside) << "segment " << n << " sample " << i;
        }
    }
}
