package vsdk.toolkit.render.illumination;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/illumination/ConstantAmbientProviderTest.cpp`;
each test method has the name of its cpp test.
*/
class ConstantAmbientProviderTest
{
    @Test
    void given_ambientAndPointLights_when_evaluating_then_sumsOnlyTheAmbientEmissions()
    {
        // 1. Arrange
        AmbientLight ambient1 = new AmbientLight(new ColorRgb(0.1, 0.2, 0.3));
        PointLight point = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(5, 5, 5));
        AmbientLight ambient2 = new AmbientLight(new ColorRgb(0.25, 0.5, 0.75));
        ArrayList<Light> lights = new ArrayList<>();
        lights.add(ambient1);
        lights.add(point);
        lights.add(ambient2);
        RayHit hit = new RayHit();
        SimpleMaterial material = new SimpleMaterial();
        ConstantAmbientProvider provider = new ConstantAmbientProvider();

        // Action
        ColorRgb irradiance = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material));

        // Assert
        expectDoubleEq(0.35, irradiance.r());
        expectDoubleEq(0.7, irradiance.g());
        expectDoubleEq(1.05, irradiance.b());
        expectEq(IndirectIlluminationReflectance.AMBIENT_COEFFICIENT, provider.getReflectance());
        expectFalse(provider.includesDirectDiffuse());
        expectEq("constantAmbient", provider.getName());
    }

    @Test
    void given_noAmbientLights_when_evaluating_then_irradianceIsBlack()
    {
        // 1. Arrange
        PointLight point = new PointLight(new Vector3Dd(1, 2, 3), new ColorRgb(1, 1, 1));
        ArrayList<Light> lights = new ArrayList<>();
        lights.add(point);
        lights.add(null);
        RayHit hit = new RayHit();
        ConstantAmbientProvider provider = new ConstantAmbientProvider();

        // Action
        ColorRgb irradiance = provider.evaluateIrradiance(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), null));

        // Assert
        expectEq(0.0, irradiance.r());
        expectEq(0.0, irradiance.g());
        expectEq(0.0, irradiance.b());
    }
}
