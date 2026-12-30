package vsdk.toolkit.render.illumination;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/illumination/NoIndirectIlluminationProviderTest.cpp`;
each test method has the name of its cpp test.
*/
class NoIndirectIlluminationProviderTest
{
    @Test
    void given_ambientLight_when_evaluating_then_irradianceIsBlack()
    {
        // 1. Arrange
        AmbientLight ambient = new AmbientLight(new ColorRgb(1, 1, 1));
        ArrayList<Light> lights = new ArrayList<>();
        lights.add(ambient);
        RayHit hit = new RayHit();
        SimpleMaterial material = new SimpleMaterial();
        NoIndirectIlluminationProvider provider = new NoIndirectIlluminationProvider();

        // Action
        ColorRgb irradiance = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material));
        IndirectIlluminationProvider copy = provider.copy();

        // Assert
        expectEq(0.0, irradiance.r());
        expectEq(0.0, irradiance.g());
        expectEq(0.0, irradiance.b());
        expectFalse(provider.includesDirectDiffuse());
        expectEq("noIndirectIllumination", copy.getName());
    }
}
