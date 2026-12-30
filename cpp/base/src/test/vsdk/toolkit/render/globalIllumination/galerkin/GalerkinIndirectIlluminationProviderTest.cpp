#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/PlanarFace.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinFaceLocator.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/GalerkinIndirectIlluminationProvider.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinState.h"

namespace {

class FixedFaceLocator final : public GalerkinFaceLocator {
  private:
    int faceIndex;

  public:
    explicit FixedFaceLocator(int inFaceIndex) : faceIndex(inFaceIndex) {}
    int locateFace(const IndirectIlluminationQuery & /*query*/) const final { return faceIndex; }
};

/**
A unit square face 0 on z = 0 with a constant basis, whose top-level element
holds the given radiance
*/
class GalerkinSquareSolve {
  private:
    GalerkinFaceTable faces;
    GalerkinState state;
    GalerkinElement *element;

  public:

    GalerkinSquareSolve(const ColorRgb &rd, const ColorRgb &ed, bool lightSource, const ColorRgb &radiance) :
        faces(), state(), element(nullptr)
    {
        const Vector3Dd corners[4] = {
            Vector3Dd(0, 0, 0), Vector3Dd(1, 0, 0), Vector3Dd(1, 1, 0), Vector3Dd(0, 1, 0)
        };
        faces.addFace(0, PlanarFace(4, corners), rd, ed, lightSource, -1);
        state.setBasisType(GalerkinBasisType::GALERKIN_CONSTANT);
        state.setFaces(&faces);
        element = GalerkinElement::createTopLevel(&state, 0);
        state.setTopLevelElement(0, element);
        element->getRadiance()[0] = radiance;
    }

    GalerkinState &getState() { return state; }

    ~GalerkinSquareSolve() {
        state.setTopLevelElement(0, nullptr);
        delete element;
        state.setFaces(nullptr);
    }
};

ColorRgb evaluateAtCenter(const GalerkinIndirectIlluminationProvider &provider) {
    java::ArrayList<Light *> lights;
    RayHit hit;
    hit.setPoint(Vector3Dd(0.5, 0.5, 0.0));
    return provider.evaluateIrradiance(IndirectIlluminationQuery(lights, &hit, Vector3Dd(0, 0, 1), nullptr));
}

}

TEST(GalerkinIndirectIlluminationProviderTest, given_reflectingFace_when_evaluating_then_returnsRadianceOverReflectance) {
    // 1. Arrange
    GalerkinSquareSolve solve(ColorRgb(0.5, 0.25, 0.0), ColorRgb(0, 0, 0), false, ColorRgb(0.2, 0.1, 0.0));
    FixedFaceLocator locator(0);
    GalerkinIndirectIlluminationProvider provider(&solve.getState(), &locator);

    // Action
    const ColorRgb irradiance = evaluateAtCenter(provider);

    // Assert: E / pi = L / rho, and zero where rho is zero
    EXPECT_NEAR(0.4, irradiance.getR(), 1e-12);
    EXPECT_NEAR(0.4, irradiance.getG(), 1e-12);
    EXPECT_EQ(0.0, irradiance.getB());
    EXPECT_EQ(IndirectIlluminationReflectance::DIFFUSE_REFLECTANCE, provider.getReflectance());
    EXPECT_TRUE(provider.includesDirectDiffuse());
    EXPECT_STREQ("galerkinRadiosity", provider.getName());
}

TEST(GalerkinIndirectIlluminationProviderTest, given_lightSourceAndAmbient_when_evaluating_then_excludesEmissionAndAddsAmbient) {
    // 1. Arrange: the face emits pi * 0.1 (its self-emitted radiance is 0.1)
    GalerkinSquareSolve solve(ColorRgb(0.5, 0.5, 0.5), ColorRgb(M_PI * 0.1, M_PI * 0.1, M_PI * 0.1), true, ColorRgb(0.3, 0.3, 0.3));
    solve.getState().setUseAmbientRadiance(true);
    solve.getState().setAmbientRadiance(ColorRgb(0.01, 0.02, 0.03));
    FixedFaceLocator locator(0);
    GalerkinIndirectIlluminationProvider provider(&solve.getState(), &locator);

    // Action
    const ColorRgb irradiance = evaluateAtCenter(provider);

    // Assert: (L - Ed) / rho + ambient
    EXPECT_NEAR(0.41, irradiance.getR(), 1e-12);
    EXPECT_NEAR(0.42, irradiance.getG(), 1e-12);
    EXPECT_NEAR(0.43, irradiance.getB(), 1e-12);
}

TEST(GalerkinIndirectIlluminationProviderTest, given_pointOffTheSolve_when_evaluating_then_irradianceIsBlack) {
    // 1. Arrange
    GalerkinSquareSolve solve(ColorRgb(0.5, 0.5, 0.5), ColorRgb(0, 0, 0), false, ColorRgb(0.3, 0.3, 0.3));
    FixedFaceLocator locator(-1);
    GalerkinIndirectIlluminationProvider provider(&solve.getState(), &locator);

    // Action
    const ColorRgb irradiance = evaluateAtCenter(provider);
    IndirectIlluminationProvider *copy = provider.copy();
    const ColorRgb copied = evaluateAtCenter(*static_cast<GalerkinIndirectIlluminationProvider *>(copy));
    delete copy;

    // Assert
    EXPECT_EQ(0.0, irradiance.getR());
    EXPECT_EQ(0.0, irradiance.getG());
    EXPECT_EQ(0.0, irradiance.getB());
    EXPECT_EQ(0.0, copied.getR());
}
