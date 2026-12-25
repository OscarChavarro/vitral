#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/sampling/MultipleImportanceSampling.h"
#include "vsdk/toolkit/render/sampling/PathVertex.h"
#include "vsdk/toolkit/render/sampling/WeightedChoice.h"

TEST(SamplingTest, given_weights_when_sampling_then_theChoiceFollowsThemAndTheVariateIsRescaled)
{
    WeightedChoice choice;
    choice.add(1.0);
    choice.add(3.0);
    int count = 0;
    for ( int i = 0; i < 1000; i++ ) {
        double x = (i + 0.5) / 1000.0;
        double probability = 0.0;
        const int chosen = choice.sample(&x, &probability);
        count += chosen;
        EXPECT_DOUBLE_EQ(chosen == 0 ? 0.25 : 0.75, probability);
        EXPECT_GE(x, -1e-12);
        EXPECT_LE(x, 1.0 + 1e-12);
    }
    EXPECT_EQ(750, count);
}

TEST(SamplingTest, given_noElements_when_sampling_then_nothingIsChosen)
{
    WeightedChoice choice;
    double x = 0.5;
    double probability = 7.0;
    EXPECT_EQ(-1, choice.sample(&x, &probability));
    EXPECT_DOUBLE_EQ(0.5, x);
    EXPECT_DOUBLE_EQ(7.0, probability);
}

TEST(SamplingTest, given_twoTechniques_when_weighting_then_theWeightsAddToOne)
{
    const double light = MultipleImportanceSampling::power(4 * 0.2);
    const double bsdf = MultipleImportanceSampling::power(1 * 0.6);
    EXPECT_DOUBLE_EQ(1.0, MultipleImportanceSampling::weight(light, bsdf) + MultipleImportanceSampling::weight(bsdf, light));
    EXPECT_GT(MultipleImportanceSampling::weight(light, bsdf), 0.5);
}

TEST(SamplingTest, given_aVertexReached_when_goingBack_then_densitiesUseTheSameGeometry)
{
    PathVertex vertex;
    vertex.arrive(0.5, 0.8, 0.4, 4.0);
    EXPECT_DOUBLE_EQ(0.08, vertex.getGeometricFactor());
    EXPECT_DOUBLE_EQ(0.05, vertex.getPdfFromPrev());
    // With one direction density for both ways, only the cosine changes
    EXPECT_DOUBLE_EQ(PathVertex::areaDensity(0.5, 0.8, 4.0), vertex.previousAreaDensity(0.5, 0.4));
}

TEST(SamplingTest, given_aChoice_when_cleared_then_onlyTheNewWeightsCount)
{
    // 1. Arrange
    WeightedChoice choice;
    choice.add(5.0);
    choice.add(7.0);
    double x = 0.75;
    double probability = 0.0;

    // Action
    choice.clear();
    const int cleared = choice.size();
    choice.add(2.0);
    const int chosen = choice.sample(&x, &probability);

    // Assert
    EXPECT_EQ(0, cleared);
    EXPECT_EQ(1, choice.size());
    EXPECT_EQ(2.0, choice.getTotal());
    EXPECT_EQ(0, chosen);
    EXPECT_DOUBLE_EQ(1.0, probability);
    EXPECT_DOUBLE_EQ(0.75, x);
}
