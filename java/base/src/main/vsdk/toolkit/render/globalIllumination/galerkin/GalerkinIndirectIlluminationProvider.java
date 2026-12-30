package vsdk.toolkit.render.globalIllumination.galerkin;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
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
    /// BORROW: state of the solver; must outlive this provider.
    private final GalerkinState galerkinStateRef;
    /// BORROW: face locator of the host; must outlive this provider.
    private final GalerkinFaceLocator faceLocatorRef;

    /// BORROW: `inGalerkinStateRef`: kept in attribute `galerkinStateRef` (see its owner).
    /// BORROW: `inFaceLocatorRef`: kept in attribute `faceLocatorRef` (see its owner).
    public GalerkinIndirectIlluminationProvider(GalerkinState inGalerkinStateRef, GalerkinFaceLocator inFaceLocatorRef) {
        galerkinStateRef = inGalerkinStateRef;
        faceLocatorRef = inFaceLocatorRef;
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
        if ( galerkinStateRef == null || faceLocatorRef == null || query.getHit() == null
          || galerkinStateRef.getFaces() == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        final int faceIndex = faceLocatorRef.locateFace(query);
        if ( faceIndex < 0 || faceIndex >= galerkinStateRef.getFaces().getNumberOfFaces() ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        /// BORROW: result of `GalerkinState.topLevelElementOrNull`; valid in this method.
        final GalerkinElement topLevelElementRef = galerkinStateRef.topLevelElementOrNull(faceIndex);
        if ( topLevelElementRef == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        Vector2Dd uv = new Vector2Dd();
        galerkinStateRef.getFaces().getFace(faceIndex).uniformParameters(query.getHit().getPoint(), uv);
        double[] u = {uv.x()};
        double[] v = {uv.y()};
        /// BORROW: result of `GalerkinElement.regularLeafAtPoint`; valid in this method.
        final GalerkinElement leafRef = topLevelElementRef.regularLeafAtPoint(u, v);
        final ColorRgb radiance = GalerkinBasis.radianceAtPoint(leafRef, leafRef.getRadiance(), u[0], v[0]);
        final ColorRgbCell emitted = topLevelElementRef.getEd();
        final ColorRgbCell reflectance = topLevelElementRef.getRd();

        ColorRgb irradiance = new ColorRgb(
            irradianceOverPi(radiance.getR(), emitted.getR(), reflectance.getR()),
            irradianceOverPi(radiance.getG(), emitted.getG(), reflectance.getG()),
            irradianceOverPi(radiance.getB(), emitted.getB(), reflectance.getB()));
        if ( galerkinStateRef.getUseAmbientRadiance() != 0 ) {
            irradiance = irradiance.add(galerkinStateRef.getAmbientRadiance());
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

    /// OWN (return): new object; the caller holds it.
    @Override
    public IndirectIlluminationProvider copy() {
        return new GalerkinIndirectIlluminationProvider(galerkinStateRef, faceLocatorRef);
    }
}
