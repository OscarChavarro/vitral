#include <gtest/gtest.h>
#include <math.h>
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/QuadratureWeights.h"
#include "vsdk/toolkit/numericalAnalysis/sphericalHarmonics/SphericalHarmonicTestFunctions.h"

TEST(QuadratureWeightsTest, SupportsPowerOfTwoBandwidthsFrom4To1024) {
    int bandwidth;

    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        // Action
        const QuadratureWeights weights(bandwidth);

        // Assert
        EXPECT_TRUE(weights.isValid());
        EXPECT_EQ(bandwidth, weights.getBandwidth());
        EXPECT_EQ(2 * bandwidth, weights.getNumberOfWeights());
        EXPECT_TRUE(weights.getEvenOrderWeights() != NULL);
        EXPECT_TRUE(weights.getOddOrderWeights() != NULL);
    }
}

TEST(QuadratureWeightsTest, RejectsUnsupportedBandwidths) {
    // Arrange
    const int bandwidths[] = {-4, 0, 1, 2, 3, 12, 31, 2048};
    int i;

    for ( i = 0; i < 8; i++ ) {
        // Action
        const QuadratureWeights weights(bandwidths[i]);

        // Assert
        EXPECT_FALSE(weights.isValid());
        EXPECT_TRUE(weights.getEvenOrderWeights() == NULL);
        EXPECT_TRUE(weights.getOddOrderWeights() == NULL);
    }
}

TEST(QuadratureWeightsTest, SelectsTheWeightsByTheParityOfTheOrder) {
    // Arrange
    const QuadratureWeights weights(32);

    // Action & Assert
    EXPECT_EQ(weights.getEvenOrderWeights(), weights.getWeightsForOrder(0));
    EXPECT_EQ(weights.getOddOrderWeights(), weights.getWeightsForOrder(1));
    EXPECT_EQ(weights.getEvenOrderWeights(), weights.getWeightsForOrder(30));
    EXPECT_EQ(weights.getOddOrderWeights(), weights.getWeightsForOrder(31));
    EXPECT_NE(weights.getEvenOrderWeights(), weights.getOddOrderWeights());
}

TEST(QuadratureWeightsTest, InstancesShareTheConstantTables) {
    // Action
    const QuadratureWeights first(64);
    const QuadratureWeights second(64);
    const QuadratureWeights copy(first);

    // Assert
    EXPECT_EQ(first.getEvenOrderWeights(), second.getEvenOrderWeights());
    EXPECT_EQ(first.getOddOrderWeights(), copy.getOddOrderWeights());
}

TEST(QuadratureWeightsTest, KeepsTheValuesOfTheOriginalTables) {
    // Action
    const QuadratureWeights weights4(4);
    const QuadratureWeights weights32(32);

    // Assert
    EXPECT_EQ(0.06698294569888951, weights4.getEvenOrderWeights()[0]);
    EXPECT_EQ(0.06698294569889861, weights4.getEvenOrderWeights()[7]);
    EXPECT_EQ(0.0130677244459852, weights4.getOddOrderWeights()[0]);
    EXPECT_EQ(0.001051287070134, weights32.getEvenOrderWeights()[0]);
    EXPECT_EQ(0.0000257998762313, weights32.getOddOrderWeights()[0]);
}

// The even order weights integrate f(x) on [-1, 1], so they add up to 2
TEST(QuadratureWeightsTest, EvenOrderWeightsIntegrateTheConstantFunction) {
    int bandwidth;
    int i;

    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        // Arrange
        const QuadratureWeights weights(bandwidth);
        double sum = 0.0;

        // Action
        for ( i = 0; i < weights.getNumberOfWeights(); i++ ) {
            sum += weights.getEvenOrderWeights()[i];
        }

        // Assert
        EXPECT_NEAR(2.0, sum, 1.0e-10) << "bandwidth " << bandwidth;
    }
}

// The odd order weights carry a sin(theta) factor: they add up to the
// integral of sin^2 on [0, pi], pi / 2, better as the bandwidth grows
TEST(QuadratureWeightsTest, OddOrderWeightsConvergeToHalfPi) {
    double previousError = 1.0;
    int bandwidth;
    int i;

    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        // Arrange
        const QuadratureWeights weights(bandwidth);
        double sum = 0.0;

        // Action
        for ( i = 0; i < weights.getNumberOfWeights(); i++ ) {
            sum += weights.getOddOrderWeights()[i];
        }
        const double error = fabs(sum - SphericalHarmonicTestFunctions::PI / 2);

        // Assert
        EXPECT_LT(error, previousError) << "bandwidth " << bandwidth;
        previousError = error;
    }
    EXPECT_LT(previousError, 1.0e-9);
}

TEST(QuadratureWeightsTest, WeightsArePositiveAndSymmetric) {
    int bandwidth;
    int i;

    for ( bandwidth = 4; bandwidth <= 1024; bandwidth *= 2 ) {
        // Arrange
        const QuadratureWeights weights(bandwidth);
        const int n = weights.getNumberOfWeights();
        const double *even = weights.getEvenOrderWeights();
        const double *odd = weights.getOddOrderWeights();

        for ( i = 0; i < n; i++ ) {
            // Assert
            EXPECT_GT(even[i], 0.0);
            EXPECT_GT(odd[i], 0.0);
            EXPECT_NEAR(even[i], even[n - 1 - i], 1.0e-7 * even[i]);
            EXPECT_NEAR(odd[i], odd[n - 1 - i], 1.0e-7 * odd[i]);
        }
    }
}
