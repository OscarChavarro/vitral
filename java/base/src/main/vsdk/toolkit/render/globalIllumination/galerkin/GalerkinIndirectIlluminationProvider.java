package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinBasis;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinElement;
import vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel.GalerkinState;
import vsdk.toolkit.render.illumination.IndirectIlluminationProvider;
import vsdk.toolkit.render.illumination.IndirectIlluminationQuery;
import vsdk.toolkit.render.illumination.IndirectIlluminationReflectance;

/**
Plugs a hierarchical Galerkin radiosity solution into the indirect
illumination composition of the shaders (IndirectIlluminationProvider).

Where the 1 / pi factor lives. A Lambertian surface of diffuse reflectance
rho that receives the irradiance E leaves with the radiance
L = rho / pi * E. The contract of IndirectIlluminationProvider does not
change for this provider: the contribution to the color is getReflectance()
(DIFFUSE_REFLECTANCE, rho) times evaluateIrradiance, with no pi in the
composition. The factor is applied here instead: evaluateIrradiance returns
E / pi, in the units of radiance of the solver, so that rho times it is
the reflected radiance of the solution. The solver keeps the radiance L of
every element, its self-emitted radiance Ed (the emittance of the face over
pi) and its reflectance, so E / pi = (L - Ed) / rho, channel by channel
(zero where rho is zero, which reflects nothing). When the solver displays
an ambient term, its ambient radiance is added to E / pi, as the solver
adds rho times it to the radiance it displays.

The solution already carries the direct diffuse transport (the light
sources are faces of the solve that emit), so includesDirectDiffuse is
true: the shader must not add its own direct diffuse term. The emission of
the face itself is not included: it is the shader's, as for any material.

The diffuse reflectance the shader uses should be the one the solver had
for the face (GalerkinFaceTable.getRd), otherwise rho times E / pi is not
the radiance of the solution.

The provider reads the element tables of the state: it must not be used
while the solver iterates. It owns neither the state nor the locator.
There is no GLSL counterpart: the scheme is evaluated on the CPU only.
*/
public final class GalerkinIndirectIlluminationProvider extends IndirectIlluminationProvider {
    private final GalerkinState galerkinState;
    private final GalerkinFaceLocator faceLocator;

    public GalerkinIndirectIlluminationProvider(GalerkinState inGalerkinState, GalerkinFaceLocator inFaceLocator) {
        galerkinState = inGalerkinState;
        faceLocator = inFaceLocator;
    }

    /**
    The reflected part of a channel of the radiance over the reflectance of the
    channel: E / pi for that channel, zero where the surface reflects nothing
    */
    private static double irradianceOverPi(double radiance, double emitted, double reflectance) {
        return reflectance > 0.0 ? (radiance - emitted) / reflectance : 0.0;
    }

    /** @return E / pi at the point of the query, see the class comment; black off the faces of the solve */
    @Override
    public ColorRgb evaluateIrradiance(IndirectIlluminationQuery query) {
        if ( galerkinState == null || faceLocator == null || query.getHit() == null
          || galerkinState.getFaces() == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        final int faceIndex = faceLocator.locateFace(query);
        if ( faceIndex < 0 || faceIndex >= galerkinState.getFaces().getNumberOfFaces() ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        final GalerkinElement topLevelElement = galerkinState.topLevelElementOrNull(faceIndex);
        if ( topLevelElement == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        Vector2Dd uv = new Vector2Dd();
        galerkinState.getFaces().getFace(faceIndex).uniformParameters(query.getHit().getPoint(), uv);
        double[] u = {uv.x()};
        double[] v = {uv.y()};
        final GalerkinElement leaf = topLevelElement.regularLeafAtPoint(u, v);
        final ColorRgb radiance = GalerkinBasis.radianceAtPoint(leaf, leaf.getRadiance(), u[0], v[0]);
        final ColorRgbCell emitted = topLevelElement.getEd();
        final ColorRgbCell reflectance = topLevelElement.getRd();

        ColorRgb irradiance = new ColorRgb(
            irradianceOverPi(radiance.getR(), emitted.getR(), reflectance.getR()),
            irradianceOverPi(radiance.getG(), emitted.getG(), reflectance.getG()),
            irradianceOverPi(radiance.getB(), emitted.getB(), reflectance.getB()));
        if ( galerkinState.getUseAmbientRadiance() != 0 ) {
            irradiance = irradiance.add(galerkinState.getAmbientRadiance());
        }
        return irradiance;
    }

    @Override
    public IndirectIlluminationReflectance getReflectance() {
        return IndirectIlluminationReflectance.DIFFUSE_REFLECTANCE;
    }

    @Override
    public boolean includesDirectDiffuse() {
        return true;
    }

    @Override
    public String getName() {
        return "galerkinRadiosity";
    }

    @Override
    public IndirectIlluminationProvider copy() {
        return new GalerkinIndirectIlluminationProvider(galerkinState, faceLocator);
    }
}
