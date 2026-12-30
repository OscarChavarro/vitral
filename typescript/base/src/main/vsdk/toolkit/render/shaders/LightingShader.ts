//= References:                                                             =
//= [BLIN1978b] Blinn, James F. "Simulation of wrinkled surfaces", SIGGRAPH =
//=          proceedings, 1978.                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

import { ShadowTransmittance } from "./ShadowTransmittance.js";
import type { TraceWorkspace } from "../TraceWorkspace.js";

import type { List } from "../../../../java/util/List.js";

import { ColorRgb } from "../../common/color/ColorRgb.js";
import { Ray } from "../../environment/geometry/element/Ray.js";
import { VSDK } from "../../common/VSDK.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Light } from "../../environment/light/Light.js";
import type { SimpleMaterial } from "../../environment/material/SimpleMaterial.js";
import type { Image } from "../../media/image/Image.js";
import type { NormalMap } from "../../media/image/NormalMap.js";
import type { RayHit } from "../../environment/geometry/element/RayHit.js";
import type { PreparedSimpleScene } from "../../environment/scene/PreparedSimpleScene.js";
import type { SurfaceAppearance } from "../../environment/scene/SurfaceAppearance.js";
import { Shader } from "./Shader.js";
import { CpuTextureSamplingConfig } from "./CpuTextureSamplingConfig.js";
import { IndirectIlluminationModelUtil } from "../../environment/material/IndirectIlluminationModelUtil.js";
import { IndirectIlluminationComposition } from "../illumination/IndirectIlluminationComposition.js";
import { IndirectIlluminationQuery } from "../illumination/IndirectIlluminationQuery.js";
import { IndirectIlluminationSelector } from "../illumination/IndirectIlluminationSelector.js";

/**
Heuristic Whitted model [WHIT1980] over the direct lights of the scene
(diffuse and, optionally, specular, with shadow rays), plus the indirect
illumination of an `IndirectIlluminationComposition` (by default, the
constant ambient term).

C++'s two constructors are one here: without `indirectIllumination`, the
default schemes (`IndirectIlluminationModelUtil.DEFAULT_MODELS`). The
shader keeps a copy of the composition, as the C++ member does.
*/
export abstract class LightingShader extends Shader {
    private readonly specularEnabled: boolean;
    private readonly textureEnabled: boolean;
    private readonly bumpMapEnabled: boolean;
    private readonly indirectIllumination: IndirectIlluminationComposition;
    // False when the indirect illumination already carries the direct diffuse transport
    private readonly directDiffuseEnabled: boolean;

    protected constructor(specularEnabled: boolean, textureEnabled: boolean, bumpMapEnabled: boolean);
    protected constructor(
        specularEnabled: boolean,
        textureEnabled: boolean,
        bumpMapEnabled: boolean,
        indirectIllumination: IndirectIlluminationComposition,
    );
    protected constructor(
        specularEnabled: boolean,
        textureEnabled: boolean,
        bumpMapEnabled: boolean,
        indirectIllumination?: IndirectIlluminationComposition,
    ) {
        super();
        this.specularEnabled = specularEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMapEnabled = bumpMapEnabled;
        if (indirectIllumination === undefined) {
            this.indirectIllumination = IndirectIlluminationSelector.select(
                IndirectIlluminationModelUtil.DEFAULT_MODELS,
            );
            this.directDiffuseEnabled = true;
        } else {
            this.indirectIllumination = new IndirectIlluminationComposition(indirectIllumination);
            this.directDiffuseEnabled = !indirectIllumination.includesDirectDiffuse();
        }
    }

    /// BORROW: `infoRef`, `workspaceRef`: valid during the call
    public shadeLocal(
        infoRef: RayHit,
        viewX: number,
        viewY: number,
        viewZ: number,
        lights: List<Light>,
        scene: PreparedSimpleScene,
        surface: SurfaceAppearance,
        workspaceRef: TraceWorkspace,
    ): Shader.LocalShadingResult {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this function
        const materialRef: SimpleMaterial = surface.getMaterial()!;
        /// BORROW: result of `SurfaceAppearance.getTexture`; valid in this function
        const textureRef: Image | null = surface.getTexture();
        let surfaceNormal: Vector3Dd = infoRef.getNormal();

        if (this.bumpMapEnabled) {
            surfaceNormal = LightingShader.computeBlinnPerturbedNormal(infoRef, surface.getNormalMap(), surfaceNormal);
        }

        const normalX: number = surfaceNormal.x();
        const normalY: number = surfaceNormal.y();
        const normalZ: number = surfaceNormal.z();

        // The ambient lights are the data of the indirect illumination schemes
        const indirect: ColorRgb = this.indirectIllumination.evaluateContribution(
            new IndirectIlluminationQuery(lights, infoRef, surfaceNormal, materialRef, surface.getTexture()),
        );
        let outR: number = indirect.r();
        let outG: number = indirect.g();
        let outB: number = indirect.b();

        for (let i = 0; i < lights.size(); i++) {
            /// BORROW: element of `lights`; valid in this function
            const lightRef: Light = lights.get(i);
            if (lightRef.isAmbient()) {
                continue;
            }
            const lightEmission: ColorRgb = lightRef.getEmission();

            const lightDirection: Light.LightDirection = lightRef.getDirectionAndDistance(infoRef.getPoint());
            const maxShadowDistance: number = lightDirection.maxShadowDistance();
            if (maxShadowDistance <= VSDK.EPSILON) {
                continue;
            }
            const lx: number = lightDirection.direction().x();
            const ly: number = lightDirection.direction().y();
            const lz: number = lightDirection.direction().z();

            const shadowDirection: Vector3Dd = new Vector3Dd(lx, ly, lz);
            const lightSourceRay: Ray = new Ray(infoRef.getPoint(), shadowDirection);
            let attenuation: number = lightRef.evaluateLightResponseFactor(lightSourceRay);
            if (attenuation <= 0.0) {
                continue;
            }

            const shadowFactor: number = LightingShader.shadowTransmittance(
                infoRef,
                lx,
                ly,
                lz,
                maxShadowDistance,
                scene,
                workspaceRef,
            );
            if (shadowFactor <= 0.0) {
                continue;
            }
            attenuation *= shadowFactor;

            const lambert: number = normalX * lx + normalY * ly + normalZ * lz;
            if (lambert <= 0) {
                continue;
            }

            if (this.directDiffuseEnabled) {
                const diffuse: ColorRgb = materialRef.getDiffuseReference();
                let diffuseR: number = diffuse.r();
                let diffuseG: number = diffuse.g();
                let diffuseB: number = diffuse.b();

                if (this.textureEnabled && textureRef !== null) {
                    const textureColor: ColorRgb = CpuTextureSamplingConfig.sample(
                        textureRef,
                        infoRef.getU(),
                        1 - infoRef.getV(),
                    )!;
                    diffuseR *= textureColor.r();
                    diffuseG *= textureColor.g();
                    diffuseB *= textureColor.b();
                }

                if (diffuseR + diffuseG + diffuseB > 0) {
                    outR += attenuation * lambert * diffuseR * lightEmission.r();
                    outG += attenuation * lambert * diffuseG * lightEmission.g();
                    outB += attenuation * lambert * diffuseB * lightEmission.b();
                }
            }
            if (!this.specularEnabled) {
                continue;
            }

            const specular: ColorRgb = materialRef.getSpecularReference();
            if (specular.r() + specular.g() + specular.b() <= 0) {
                continue;
            }

            const twoLambert: number = 2 * lambert;
            const reflectedViewX: number = twoLambert * normalX - lx;
            const reflectedViewY: number = twoLambert * normalY - ly;
            const reflectedViewZ: number = twoLambert * normalZ - lz;
            let spec: number = viewX * reflectedViewX + viewY * reflectedViewY + viewZ * reflectedViewZ;
            if (spec > 0) {
                spec =
                    ((specular.r() + specular.g() + specular.b()) / 3) * Math.pow(spec, materialRef.getPhongExponent());
                outR += attenuation * spec * lightEmission.r();
                outG += attenuation * spec * lightEmission.g();
                outB += attenuation * spec * lightEmission.b();
            }
        }

        return new Shader.LocalShadingResult(surfaceNormal, new ColorRgb(outR, outG, outB));
    }

    /// BORROW: `infoRef`, `workspaceRef`: valid during the call
    private static shadowTransmittance(
        infoRef: RayHit,
        lightDirX: number,
        lightDirY: number,
        lightDirZ: number,
        maxShadowDistance: number,
        scene: PreparedSimpleScene,
        workspaceRef: TraceWorkspace,
    ): number {
        const shadowOrigin: Vector3Dd = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON * lightDirX,
            infoRef.getPoint().y() + VSDK.EPSILON * lightDirY,
            infoRef.getPoint().z() + VSDK.EPSILON * lightDirZ,
        );
        const shadowDirection: Vector3Dd = new Vector3Dd(lightDirX, lightDirY, lightDirZ);
        const shadowRay: Ray = new Ray(shadowOrigin, shadowDirection);
        return ShadowTransmittance.evaluate(shadowRay, maxShadowDistance, scene, workspaceRef, true);
    }

    /// BORROW: `infoRef`, `normalMapRef`: valid during the call
    private static computeBlinnPerturbedNormal(
        infoRef: RayHit,
        normalMapRef: NormalMap | null,
        surfaceNormal: Vector3Dd,
    ): Vector3Dd {
        if (normalMapRef === null) {
            return surfaceNormal;
        }
        const normalVariation: Vector3Dd | null = CpuTextureSamplingConfig.sampleNormal(
            normalMapRef,
            infoRef.getU(),
            1 - infoRef.getV(),
        );
        if (normalVariation === null) {
            return surfaceNormal;
        }

        const baseNormal: Vector3Dd = surfaceNormal.normalized();
        const surfaceTangentU: Vector3Dd = infoRef
            .getTangent()
            .subtract(baseNormal.multiply(baseNormal.dotProduct(infoRef.getTangent())))
            .normalized();
        const surfaceTangentV: Vector3Dd = baseNormal.crossProduct(surfaceTangentU).normalized();
        const nCrossPv: Vector3Dd = baseNormal.crossProduct(surfaceTangentV);
        const nCrossPu: Vector3Dd = baseNormal.crossProduct(surfaceTangentU);

        const bumpScale: Vector3Dd = normalMapRef.getBumpMapScale();
        let nz: number = normalVariation.z();
        if (Math.abs(nz) <= VSDK.EPSILON) {
            nz = nz < 0 ? -VSDK.EPSILON : VSDK.EPSILON;
        }

        const derivativeFu: number = -2.0 * (bumpScale.z() / bumpScale.x()) * (normalVariation.x() / nz);
        const derivativeFv: number = -2.0 * (bumpScale.z() / bumpScale.y()) * (normalVariation.y() / nz);
        const normalPerturbation: Vector3Dd = nCrossPv.multiply(derivativeFu).subtract(nCrossPu.multiply(derivativeFv));
        return surfaceNormal.add(normalPerturbation).normalized();
    }
}
