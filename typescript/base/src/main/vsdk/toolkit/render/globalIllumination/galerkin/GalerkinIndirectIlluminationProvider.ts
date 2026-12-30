import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { IndirectIlluminationProvider } from "../../illumination/IndirectIlluminationProvider.js";
import type { IndirectIlluminationQuery } from "../../illumination/IndirectIlluminationQuery.js";
import { IndirectIlluminationReflectance } from "../../illumination/IndirectIlluminationReflectance.js";
import type { GalerkinFaceLocator } from "./GalerkinFaceLocator.js";
import { GalerkinBasis } from "./hierarchicalModel/GalerkinBasis.js";
import type { GalerkinState } from "./hierarchicalModel/GalerkinState.js";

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
export class GalerkinIndirectIlluminationProvider extends IndirectIlluminationProvider {
    /// BORROW: state of the solver; must outlive this provider
    private readonly galerkinStateRef: GalerkinState | null;
    /// BORROW: face locator of the host; must outlive this provider
    private readonly faceLocatorRef: GalerkinFaceLocator | null;

    /// BORROW: `galerkinStateRef`: kept in attribute `galerkinStateRef`
    /// BORROW: `faceLocatorRef`: kept in attribute `faceLocatorRef`
    public constructor(galerkinStateRef: GalerkinState | null, faceLocatorRef: GalerkinFaceLocator | null) {
        super();
        this.galerkinStateRef = galerkinStateRef;
        this.faceLocatorRef = faceLocatorRef;
    }

    /**
    The reflected part of a channel of the radiance over the reflectance of the
    channel: E / pi for that channel, zero where the surface reflects nothing
    */
    private static irradianceOverPi(radiance: number, emitted: number, reflectance: number): number {
        return reflectance > 0.0 ? (radiance - emitted) / reflectance : 0.0;
    }

    /** @return E / pi at the point of the query, see the class comment; black off the faces of the solve */
    public evaluateIrradiance(query: IndirectIlluminationQuery): ColorRgb {
        /// BORROW: attribute `galerkinStateRef`; valid in this function
        const galerkinStateRef = this.galerkinStateRef;
        /// BORROW: result of `IndirectIlluminationQuery.getHit`; valid in this function
        const hitRef = query.getHit();
        if (galerkinStateRef === null || this.faceLocatorRef === null || hitRef === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        /// BORROW: result of `GalerkinState.getFaces`; valid in this function
        const facesRef = galerkinStateRef.getFaces();
        if (facesRef === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        const faceIndex = this.faceLocatorRef.locateFace(query);
        if (faceIndex < 0 || faceIndex >= facesRef.getNumberOfFaces()) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        /// BORROW: result of `GalerkinState.topLevelElementOrNull`; valid in this function
        const topLevelElementRef = galerkinStateRef.topLevelElementOrNull(faceIndex);
        if (topLevelElementRef === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        const uv = new Vector2Dd();
        facesRef.getFace(faceIndex).uniformParameters(hitRef.getPoint(), uv);
        const u = [uv.x()];
        const v = [uv.y()];
        /// BORROW: result of `GalerkinElement.regularLeafAtPoint`; valid in this function
        const leafRef = topLevelElementRef.regularLeafAtPoint(u, v);
        const radiance = GalerkinBasis.radianceAtPoint(leafRef, leafRef.getRadiance(), u[0]!, v[0]!);
        const emitted = topLevelElementRef.getEd();
        const reflectance = topLevelElementRef.getRd();

        let r = GalerkinIndirectIlluminationProvider.irradianceOverPi(
            radiance.getRed(),
            emitted.getRed(),
            reflectance.getRed(),
        );
        let g = GalerkinIndirectIlluminationProvider.irradianceOverPi(
            radiance.getGreen(),
            emitted.getGreen(),
            reflectance.getGreen(),
        );
        let b = GalerkinIndirectIlluminationProvider.irradianceOverPi(
            radiance.getBlue(),
            emitted.getBlue(),
            reflectance.getBlue(),
        );
        if (galerkinStateRef.getUseAmbientRadiance() !== 0) {
            r += galerkinStateRef.getAmbientRadiance().getRed();
            g += galerkinStateRef.getAmbientRadiance().getGreen();
            b += galerkinStateRef.getAmbientRadiance().getBlue();
        }
        return new ColorRgb(r, g, b);
    }

    public getReflectance(): IndirectIlluminationReflectance {
        return IndirectIlluminationReflectance.DIFFUSE_REFLECTANCE;
    }

    public includesDirectDiffuse(): boolean {
        return true;
    }

    public getName(): string {
        return "galerkinRadiosity";
    }

    /// OWN (return): new object; the caller owns it
    public copy(): IndirectIlluminationProvider {
        return new GalerkinIndirectIlluminationProvider(this.galerkinStateRef, this.faceLocatorRef);
    }
}
