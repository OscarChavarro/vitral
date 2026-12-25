#include <cmath>
#include <memory>
#include <gtest/gtest.h>
#include "vsdk/toolkit/environment/light/SpotLight.h"

/**
The cone parameters `radius` and `falloff` are cosines of the angle with the
axis of the spot: full light over the radius, none under the falloff.
*/

namespace {

struct Sample {
    double cosine;
    double expected;
};

/// Spot at <0, 0, 5> pointing down
SpotLight spot(double coefficient, double radius, double falloff) {
    return SpotLight(Vector3Dd(0, 0, 5), Vector3Dd(0, 0, 1), ColorRgb(1, 1, 1), coefficient, radius, falloff);
}

/// Response to the ray from the surface to the light that forms an angle with its axis
double responseAtCosine(const SpotLight &light, double cosine) {
    const Ray ray(Vector3Dd(0, 0, 0), Vector3Dd(std::sqrt(1 - cosine*cosine), 0, cosine));
    return light.evaluateLightResponseFactor(&ray);
}

}

TEST(SpotLightTest, given_spotParameters_when_copying_then_theyAreKept) {
    // 1. Arrange
    const SpotLight light = spot(3, 0.9, 0.5);

    // Action
    const std::unique_ptr<Light> copy(light.copy());
    const SpotLight *spotCopy = dynamic_cast<const SpotLight *>(copy.get());

    // Assert
    ASSERT_NE(spotCopy, nullptr);
    EXPECT_TRUE(spotCopy->getPointsAt() == Vector3Dd(0, 0, 1));
    EXPECT_EQ(spotCopy->getCoefficient(), 3);
    EXPECT_EQ(spotCopy->getRadius(), 0.9);
    EXPECT_EQ(spotCopy->getFalloff(), 0.5);
}

TEST(SpotLightTest, given_aSpotWithoutCone_when_evaluating_then_onlyTheCoefficientAttenuates) {
    const SpotLight light = spot(2, 0, 0);
    for ( const Sample &sample : {Sample{1, 1}, {0.8, 0.64}, {0.5, 0.25}, {0, 0}, {-0.5, 0}, {-1, 0}} ) {
        EXPECT_NEAR(responseAtCosine(light, sample.cosine), sample.expected, 1.0e-12) << sample.cosine;
    }
}

/// Inside the border of the cone the light follows 3t^2 - 2t^3
TEST(SpotLightTest, given_aCone_when_evaluating_then_theBorderIsSmooth) {
    const SpotLight light = spot(0, 0.8, 0.4);
    for ( const Sample &sample : {Sample{1, 1}, {0.95, 1}, {0.8, 1}, {0.7, 0.84375}, {0.6, 0.5},
            {0.5, 0.15625}, {0.4, 0}, {0.3, 0}} ) {
        EXPECT_NEAR(responseAtCosine(light, sample.cosine), sample.expected, 1.0e-9) << sample.cosine;
    }
}

TEST(SpotLightTest, given_aConeWithoutBorder_when_evaluating_then_itIsAStep) {
    const SpotLight light = spot(0, 0.5, 0.5);
    for ( const Sample &sample : {Sample{0.75, 1}, {0.5, 0}, {0.25, 0}} ) {
        EXPECT_EQ(responseAtCosine(light, sample.cosine), sample.expected) << sample.cosine;
    }
}

TEST(SpotLightTest, given_aSpotPointingAtItself_when_evaluating_then_thereIsNoLight) {
    // 1. Arrange
    const SpotLight light(Vector3Dd(1, 1, 1), Vector3Dd(1, 1, 1), ColorRgb(1, 1, 1), 1, 0.5, 0.4);

    // Action
    const double response = responseAtCosine(light, 1);

    // Assert
    EXPECT_EQ(response, 0);
}

TEST(SpotLightTest, given_newTarget_when_setPointsAt_then_theAxisFollowsIt) {
    // 1. Arrange
    SpotLight light = spot(1, 0, 0);

    // Action
    light.setPointsAt(Vector3Dd(0, 0, 9));

    // Assert: it points up now, away from the surface under it
    EXPECT_TRUE(light.getPointsAt() == Vector3Dd(0, 0, 9));
    EXPECT_EQ(responseAtCosine(light, 1), 0);
}
