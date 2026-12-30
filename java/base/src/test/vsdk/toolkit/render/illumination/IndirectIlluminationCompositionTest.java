package vsdk.toolkit.render.illumination;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.material.SimpleMaterial;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/illumination/IndirectIlluminationCompositionTest.cpp`;
each test method has the name of its cpp test.
*/
class IndirectIlluminationCompositionTest
{
    /**
    A scheme scattered by the diffuse reflectance that carries the direct
    diffuse transport, as a complete radiosity solution would
    */
    private static final class UniformDiffuseSolution extends IndirectIlluminationProvider {
        @Override
        public ColorRgb evaluateIrradiance(IndirectIlluminationQuery query)
        {
            return new ColorRgb(0.5, 0.5, 0.5);
        }

        @Override
        public IndirectIlluminationReflectance getReflectance()
        {
            return IndirectIlluminationReflectance.DIFFUSE_REFLECTANCE;
        }

        @Override
        public boolean includesDirectDiffuse()
        {
            return true;
        }

        @Override
        public String getName()
        {
            return "uniformDiffuseSolution";
        }

        @Override
        public IndirectIlluminationProvider copy()
        {
            return new UniformDiffuseSolution();
        }
    }

    @Test
    void given_severalSchemes_when_evaluating_then_addsTheirScatteredIrradiance()
    {
        // 1. Arrange
        AmbientLight ambient = new AmbientLight(new ColorRgb(0.5, 1.0, 0.25));
        ArrayList<Light> lights = new ArrayList<>();
        lights.add(ambient);
        RayHit hit = new RayHit();
        SimpleMaterial material = new SimpleMaterial();
        material = material.withAmbient(new ColorRgb(0.2, 0.4, 0.8)).withDiffuse(new ColorRgb(1.0, 0.5, 0.0));
        IndirectIlluminationComposition composition = new IndirectIlluminationComposition();
        composition.add(new ConstantAmbientProvider());
        composition.add(new NoIndirectIlluminationProvider());
        composition.add(new UniformDiffuseSolution());
        IndirectIlluminationQuery query =
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material);

        // Action
        ColorRgb contribution = composition.evaluateContribution(query);

        // Assert
        // ambient coefficient * ambient emission + 0 + diffuse * 0.5
        expectDoubleEq(0.2 * 0.5 + 1.0 * 0.5, contribution.r());
        expectDoubleEq(0.4 * 1.0 + 0.5 * 0.5, contribution.g());
        expectDoubleEq(0.8 * 0.25, contribution.b());
        expectTrue(composition.includesDirectDiffuse());
    }

    @Test
    void given_composition_when_copying_then_copyOwnsItsProviders()
    {
        // 1. Arrange
        IndirectIlluminationComposition original = new IndirectIlluminationComposition();
        original.add(new ConstantAmbientProvider());
        IndirectIlluminationComposition assigned = new IndirectIlluminationComposition();
        assigned.add(new NoIndirectIlluminationProvider());

        // Action
        IndirectIlluminationComposition copy = new IndirectIlluminationComposition(original);
        assigned.assign(original);
        // Java port note: the original is changed where the cpp test deletes it
        original.add(new NoIndirectIlluminationProvider());

        // Assert
        expectEq(1, copy.size());
        expectEq("constantAmbient", copy.get(0).getName());
        expectEq(1, assigned.size());
        expectEq("constantAmbient", assigned.get(0).getName());
        expectFalse(copy.includesDirectDiffuse());
    }

    @Test
    void given_emptyComposition_when_evaluating_then_contributesNothing()
    {
        // 1. Arrange
        AmbientLight ambient = new AmbientLight(new ColorRgb(1, 1, 1));
        ArrayList<Light> lights = new ArrayList<>();
        lights.add(ambient);
        RayHit hit = new RayHit();
        SimpleMaterial material = new SimpleMaterial();
        IndirectIlluminationComposition composition = new IndirectIlluminationComposition();

        // Action
        ColorRgb contribution = composition.evaluateContribution(
            new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), material));

        // Assert
        expectEq(0.0, contribution.r());
        expectEq(0.0, contribution.g());
        expectEq(0.0, contribution.b());
        expectFalse(composition.includesDirectDiffuse());
    }
}
