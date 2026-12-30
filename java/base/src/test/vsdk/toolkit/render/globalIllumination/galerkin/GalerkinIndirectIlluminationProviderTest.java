package vsdk.toolkit.render.globalIllumination.galerkin;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.render.globalIllumination.galerkin.configuration.GalerkinBasisType;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinFaceTable;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.illumination.IndirectIlluminationProvider;
import vsdk.toolkit.render.illumination.IndirectIlluminationQuery;
import vsdk.toolkit.render.illumination.IndirectIlluminationReflectance;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/globalIllumination/galerkin/GalerkinIndirectIlluminationProviderTest.cpp`;
each test method has the name of its cpp test.
*/
class GalerkinIndirectIlluminationProviderTest
{
    private static final class FixedFaceLocator implements GalerkinFaceLocator {
        private final int faceIndex;

        FixedFaceLocator(int inFaceIndex) {
            faceIndex = inFaceIndex;
        }

        @Override
        public int locateFace(IndirectIlluminationQuery query) {
            return faceIndex;
        }
    }

    /**
    A unit square face 0 on z = 0 with a constant basis, whose top-level element
    holds the given radiance
    */
    private static final class GalerkinSquareSolve {
        private final GalerkinFaceTable faces;
        private final GalerkinState state;
        private final GalerkinElement element;

        GalerkinSquareSolve(ColorRgb rd, ColorRgb ed, boolean lightSource, ColorRgb radiance) {
            faces = new GalerkinFaceTable();
            state = new GalerkinState();
            final Vector3Dd[] corners = {
                new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(0, 1, 0)
            };
            faces.addFace(0, new PlanarFace(4, corners), rd, ed, lightSource, -1);
            state.setBasisType(GalerkinBasisType.GALERKIN_CONSTANT);
            state.setFaces(faces);
            element = GalerkinElement.createTopLevel(state, 0);
            state.setTopLevelElement(0, element);
            element.getRadiance()[0].set(radiance);
        }

        GalerkinState getState() {
            return state;
        }

        /** The counterpart of the C++ destructor */
        void destroy() {
            state.setTopLevelElement(0, null);
            element.destroy();
            state.setFaces(null);
        }
    }

    private static ColorRgb evaluateAtCenter(IndirectIlluminationProvider provider) {
        ArrayList<Light> lights = new ArrayList<>();
        RayHit hit = new RayHit();
        hit.setPoint(new Vector3Dd(0.5, 0.5, 0.0));
        return provider.evaluateIrradiance(new IndirectIlluminationQuery(lights, hit, new Vector3Dd(0, 0, 1), null));
    }

    @Test
    void given_reflectingFace_when_evaluating_then_returnsRadianceOverReflectance()
    {
        // 1. Arrange
        GalerkinSquareSolve solve = new GalerkinSquareSolve(new ColorRgb(0.5, 0.25, 0.0), new ColorRgb(0, 0, 0), false, new ColorRgb(0.2, 0.1, 0.0));
        FixedFaceLocator locator = new FixedFaceLocator(0);
        GalerkinIndirectIlluminationProvider provider = new GalerkinIndirectIlluminationProvider(solve.getState(), locator);

        // Action
        final ColorRgb irradiance = evaluateAtCenter(provider);

        // Assert: E / pi = L / rho, and zero where rho is zero
        expectNear(0.4, irradiance.getR(), 1e-12);
        expectNear(0.4, irradiance.getG(), 1e-12);
        expectEq(0.0, irradiance.getB());
        expectEq(IndirectIlluminationReflectance.DIFFUSE_REFLECTANCE, provider.getReflectance());
        expectTrue(provider.includesDirectDiffuse());
        expectEq("galerkinRadiosity", provider.getName());
        solve.destroy();
    }

    @Test
    void given_lightSourceAndAmbient_when_evaluating_then_excludesEmissionAndAddsAmbient()
    {
        // 1. Arrange: the face emits pi * 0.1 (its self-emitted radiance is 0.1)
        GalerkinSquareSolve solve = new GalerkinSquareSolve(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(Math.PI * 0.1, Math.PI * 0.1, Math.PI * 0.1), true, new ColorRgb(0.3, 0.3, 0.3));
        solve.getState().setUseAmbientRadiance(1);
        solve.getState().setAmbientRadiance(new ColorRgb(0.01, 0.02, 0.03));
        FixedFaceLocator locator = new FixedFaceLocator(0);
        GalerkinIndirectIlluminationProvider provider = new GalerkinIndirectIlluminationProvider(solve.getState(), locator);

        // Action
        final ColorRgb irradiance = evaluateAtCenter(provider);

        // Assert: (L - Ed) / rho + ambient
        expectNear(0.41, irradiance.getR(), 1e-12);
        expectNear(0.42, irradiance.getG(), 1e-12);
        expectNear(0.43, irradiance.getB(), 1e-12);
        solve.destroy();
    }

    @Test
    void given_pointOffTheSolve_when_evaluating_then_irradianceIsBlack()
    {
        // 1. Arrange
        GalerkinSquareSolve solve = new GalerkinSquareSolve(new ColorRgb(0.5, 0.5, 0.5), new ColorRgb(0, 0, 0), false, new ColorRgb(0.3, 0.3, 0.3));
        FixedFaceLocator locator = new FixedFaceLocator(-1);
        GalerkinIndirectIlluminationProvider provider = new GalerkinIndirectIlluminationProvider(solve.getState(), locator);

        // Action
        final ColorRgb irradiance = evaluateAtCenter(provider);
        final IndirectIlluminationProvider copy = provider.copy();
        final ColorRgb copied = evaluateAtCenter(copy);

        // Assert
        expectEq(0.0, irradiance.getR());
        expectEq(0.0, irradiance.getG());
        expectEq(0.0, irradiance.getB());
        expectEq(0.0, copied.getR());
        solve.destroy();
    }
}
