#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/AmbientLight.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/illumination/ConstantAmbientProvider.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationComposition.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/illumination/NoIndirectIlluminationProvider.h"

namespace {

/**
A scheme scattered by the diffuse reflectance that carries the direct
diffuse transport, as a complete radiosity solution would
*/
class UniformDiffuseSolution : public IndirectIlluminationProvider {
  public:
    ColorRgb evaluateIrradiance(const IndirectIlluminationQuery& query) const override
    {
        (void)query;
        return ColorRgb(0.5, 0.5, 0.5);
    }
    IndirectIlluminationReflectance getReflectance() const override
    {
        return IndirectIlluminationReflectance::DIFFUSE_REFLECTANCE;
    }
    bool includesDirectDiffuse() const override { return true; }
    const char* getName() const override { return "uniformDiffuseSolution"; }
    IndirectIlluminationProvider* copy() const override { return new UniformDiffuseSolution(*this); }
};

}

TEST(IndirectIlluminationCompositionTest, given_severalSchemes_when_evaluating_then_addsTheirScatteredIrradiance) {
    // 1. Arrange
    AmbientLight ambient(ColorRgb(0.5, 1.0, 0.25));
    java::ArrayList<Light*> lights;
    lights.add(&ambient);
    RayHit hit;
    SimpleMaterial material;
    material = material.withAmbient(ColorRgb(0.2, 0.4, 0.8)).withDiffuse(ColorRgb(1.0, 0.5, 0.0));
    IndirectIlluminationComposition composition;
    composition.add(new ConstantAmbientProvider());
    composition.add(new NoIndirectIlluminationProvider());
    composition.add(new UniformDiffuseSolution());
    IndirectIlluminationQuery query(lights, &hit, Vector3Dd(0, 0, 1), &material);

    // Action
    ColorRgb contribution = composition.evaluateContribution(query);

    // Assert
    // ambient coefficient * ambient emission + 0 + diffuse * 0.5
    EXPECT_DOUBLE_EQ(0.2 * 0.5 + 1.0 * 0.5, contribution.r());
    EXPECT_DOUBLE_EQ(0.4 * 1.0 + 0.5 * 0.5, contribution.g());
    EXPECT_DOUBLE_EQ(0.8 * 0.25, contribution.b());
    EXPECT_TRUE(composition.includesDirectDiffuse());
}

TEST(IndirectIlluminationCompositionTest, given_composition_when_copying_then_copyOwnsItsProviders) {
    // 1. Arrange
    IndirectIlluminationComposition* original = new IndirectIlluminationComposition();
    original->add(new ConstantAmbientProvider());
    IndirectIlluminationComposition assigned;
    assigned.add(new NoIndirectIlluminationProvider());

    // Action
    IndirectIlluminationComposition copy(*original);
    assigned = *original;
    delete original;

    // Assert
    ASSERT_EQ(1, copy.size());
    EXPECT_STREQ("constantAmbient", copy.get(0)->getName());
    ASSERT_EQ(1, assigned.size());
    EXPECT_STREQ("constantAmbient", assigned.get(0)->getName());
    EXPECT_FALSE(copy.includesDirectDiffuse());
}

TEST(IndirectIlluminationCompositionTest, given_emptyComposition_when_evaluating_then_contributesNothing) {
    // 1. Arrange
    AmbientLight ambient(ColorRgb(1, 1, 1));
    java::ArrayList<Light*> lights;
    lights.add(&ambient);
    RayHit hit;
    SimpleMaterial material;
    IndirectIlluminationComposition composition;

    // Action
    ColorRgb contribution = composition.evaluateContribution(
        IndirectIlluminationQuery(lights, &hit, Vector3Dd(0, 0, 1), &material));

    // Assert
    EXPECT_EQ(0.0, contribution.r());
    EXPECT_EQ(0.0, contribution.g());
    EXPECT_EQ(0.0, contribution.b());
    EXPECT_FALSE(composition.includesDirectDiffuse());
}
