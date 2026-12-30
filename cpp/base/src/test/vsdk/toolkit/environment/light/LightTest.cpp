#include <memory>
#include <typeinfo>
#include <vector>
#include <gtest/gtest.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/light/DirectionalLight.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/light/SpotLight.h"

namespace {

const double EPSILON = 1.0e-12;
const ColorRgb EMISSION(0.25, 0.5, 0.75);
const Ray ANY_RAY(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 1));

typedef std::vector<std::shared_ptr<Light>> Lights;

Lights positionalLights() {
    return {
        std::make_shared<PointLight>(Vector3Dd(1, 2, 3), EMISSION),
        std::make_shared<SpotLight>(Vector3Dd(1, 2, 3), Vector3Dd(0, 0, 0), EMISSION, 2, 0.9, 0.5)};
}

Lights lights() {
    Lights all = positionalLights();
    all.push_back(std::make_shared<AmbientLight>(EMISSION));
    all.push_back(std::make_shared<DirectionalLight>(Vector3Dd(0, 0, -2), EMISSION));
    return all;
}

void expectColor(const ColorRgb &color, const ColorRgb &expected) {
    EXPECT_EQ(color.getR(), expected.getR());
    EXPECT_EQ(color.getG(), expected.getG());
    EXPECT_EQ(color.getB(), expected.getB());
}

}

TEST(LightTest, given_aNewLight_when_created_then_itHasItsEmissionAndDefaultIdentity) {
    for ( const std::shared_ptr<Light> &light : lights() ) {
        const Light &tracedLight = *light;
        SCOPED_TRACE(typeid(tracedLight).name());
        const bool ambient = dynamic_cast<AmbientLight *>(light.get()) != nullptr;

        // Assert
        expectColor(light->getEmission(), EMISSION);
        EXPECT_EQ(light->getId(), 0);
        EXPECT_TRUE(light->getName().isEmpty());
        EXPECT_EQ(light->isAmbient(), ambient);
    }
}

TEST(LightTest, given_aModifiedLight_when_copying_then_theCopyIsEqualAndIndependent) {
    for ( const std::shared_ptr<Light> &light : lights() ) {
        const Light &tracedLight = *light;
        SCOPED_TRACE(typeid(tracedLight).name());
        // 1. Arrange
        const Vector3Dd position = light->getPosition();
        light->setId(7);
        light->setName("lamp");
        light->setEmission(ColorRgb(1, 0, 0));

        // Action
        const std::unique_ptr<Light> copy(light->copy());
        light->setId(8);
        light->setName("other");
        light->setEmission(EMISSION);
        light->setPosition(Vector3Dd(9, 9, 9));

        // Assert
        const Light &copiedLight = *copy;
        EXPECT_TRUE(typeid(copiedLight) == typeid(tracedLight));
        EXPECT_NE(copy.get(), light.get());
        EXPECT_EQ(copy->getId(), 7);
        EXPECT_STREQ(copy->getName().c_str(), "lamp");
        expectColor(copy->getEmission(), ColorRgb(1, 0, 0));
        EXPECT_TRUE(copy->getPosition() == position);
        EXPECT_TRUE(light->getPosition() == Vector3Dd(9, 9, 9));
    }
}

TEST(LightTest, given_anAmbientLight_when_sampled_then_itHasNoDirectionNorResponse) {
    // 1. Arrange
    const AmbientLight light(EMISSION);
    Vector3Dd direction(1, 1, 1);
    double maxShadowDistance = 1;

    // Action
    light.getDirectionAndDistance(Vector3Dd(1, 2, 3), &direction, &maxShadowDistance);
    const double response = light.evaluateLightResponseFactor(&ANY_RAY);

    // Assert
    EXPECT_TRUE(direction == Vector3Dd(0, 0, 0));
    EXPECT_EQ(maxShadowDistance, 0);
    EXPECT_EQ(response, 0);
}

TEST(LightTest, given_aDirectionalLight_when_sampled_then_itIsOppositeToItsDirectionAndEndless) {
    // 1. Arrange
    const DirectionalLight light(Vector3Dd(0, 3, -4), EMISSION);
    Vector3Dd near;
    Vector3Dd far;
    double nearDistance = 0;
    double farDistance = 0;

    // Action
    light.getDirectionAndDistance(Vector3Dd(0, 0, 0), &near, &nearDistance);
    light.getDirectionAndDistance(Vector3Dd(100, -50, 7), &far, &farDistance);
    const double response = light.evaluateLightResponseFactor(&ANY_RAY);

    // Assert
    EXPECT_NEAR(Vector3Dd::distance(near, Vector3Dd(0, -0.6, 0.8)), 0, EPSILON);
    EXPECT_EQ(nearDistance, 1e308);
    EXPECT_TRUE(far == near);
    EXPECT_EQ(farDistance, nearDistance);
    EXPECT_EQ(response, 1);
}

TEST(LightTest, given_aLightWithPosition_when_sampled_then_theDirectionGoesFromTheSurfaceToTheLight) {
    for ( const std::shared_ptr<Light> &light : positionalLights() ) {
        const Light &tracedLight = *light;
        SCOPED_TRACE(typeid(tracedLight).name());
        // 1. Arrange
        Vector3Dd direction;
        double maxShadowDistance = 0;

        // Action
        light->getDirectionAndDistance(Vector3Dd(1, 5, 7), &direction, &maxShadowDistance);

        // Assert
        EXPECT_NEAR(Vector3Dd::distance(direction, Vector3Dd(0, -0.6, -0.8)), 0, EPSILON);
        EXPECT_NEAR(maxShadowDistance, 5 - VSDK::EPSILON, EPSILON);
    }
}

TEST(LightTest, given_aLightWithPosition_when_theSurfaceIsAtTheLight_then_thereIsNoDirection) {
    for ( const std::shared_ptr<Light> &light : positionalLights() ) {
        const Light &tracedLight = *light;
        SCOPED_TRACE(typeid(tracedLight).name());
        // 1. Arrange
        Vector3Dd direction(1, 1, 1);
        double maxShadowDistance = 1;

        // Action
        light->getDirectionAndDistance(light->getPosition(), &direction, &maxShadowDistance);

        // Assert
        EXPECT_TRUE(direction == Vector3Dd(0, 0, 0));
        EXPECT_EQ(maxShadowDistance, 0);
    }
}

TEST(LightTest, given_aPointLight_when_evaluatingTheResponse_then_itIsNotAttenuated) {
    // 1. Arrange
    const PointLight light(Vector3Dd(1, 2, 3), EMISSION);

    // Action
    const double response = light.evaluateLightResponseFactor(&ANY_RAY);

    // Assert
    EXPECT_EQ(response, 1);
}
