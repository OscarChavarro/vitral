import { ColorRgb } from "../../../common/color/ColorRgb.js";
import { Vector2Dd } from "../../../common/linealAlgebra/Vector2Dd.js";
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
    private readonly galerkinState: GalerkinState | null;
    private readonly faceLocator: GalerkinFaceLocator | null;

    public constructor(galerkinState: GalerkinState | null, faceLocator: GalerkinFaceLocator | null) {
        super();
        this.galerkinState = galerkinState;
        this.faceLocator = faceLocator;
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
        const galerkinState = this.galerkinState;
        const hit = query.getHit();
        if (galerkinState === null || this.faceLocator === null || hit === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        const faces = galerkinState.getFaces();
        if (faces === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        const faceIndex = this.faceLocator.locateFace(query);
        if (faceIndex < 0 || faceIndex >= faces.getNumberOfFaces()) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        const topLevelElement = galerkinState.topLevelElementOrNull(faceIndex);
        if (topLevelElement === null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        const uv = new Vector2Dd();
        faces.getFace(faceIndex).uniformParameters(hit.getPoint(), uv);
        const u = [uv.x()];
        const v = [uv.y()];
        const leaf = topLevelElement.regularLeafAtPoint(u, v);
        const radiance = GalerkinBasis.radianceAtPoint(leaf, leaf.getRadiance(), u[0]!, v[0]!);
        const emitted = topLevelElement.getEd();
        const reflectance = topLevelElement.getRd();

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
        if (galerkinState.getUseAmbientRadiance() !== 0) {
            r += galerkinState.getAmbientRadiance().getRed();
            g += galerkinState.getAmbientRadiance().getGreen();
            b += galerkinState.getAmbientRadiance().getBlue();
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

    public copy(): IndirectIlluminationProvider {
        return new GalerkinIndirectIlluminationProvider(this.galerkinState, this.faceLocator);
    }
}
