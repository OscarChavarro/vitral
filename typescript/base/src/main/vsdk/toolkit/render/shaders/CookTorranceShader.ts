//= References:                                                             =
//= [COOK1982] Cook, Robert L.; Torrance, Kenneth E. "A Reflectance Model   =
//= for Computer Graphics", ACM Transactions on Graphics, 1982.             =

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
import { MicroFacetedMaterial } from "../../environment/material/MicroFacetedMaterial.js";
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
Port of the Java private record `CookTorranceShader.MicrofacetParams`.
*/
class _MicrofacetParams {
    public constructor(
        private readonly roughness: number,
        private readonly alpha: number,
        private readonly fresnelF0: ColorRgb,
        private readonly kd: number,
        private readonly ks: number,
    ) {}

    public getRoughness(): number {
        return this.roughness;
    }

    public getAlpha(): number {
        return this.alpha;
    }

    public getFresnelF0(): ColorRgb {
        return this.fresnelF0;
    }

    public getKd(): number {
        return this.kd;
    }

    public getKs(): number {
        return this.ks;
    }
}

export class CookTorranceShader extends Shader {
    private static readonly DEFAULT_ROUGHNESS = 0.35;
    private static readonly MIN_ROUGHNESS = 0.02;
    private static readonly EPS = 1e-8;

    private readonly textureEnabled: boolean;
    private readonly bumpMapEnabled: boolean;
    private readonly indirectIllumination: IndirectIlluminationComposition;
    // False when the indirect illumination already carries the direct diffuse transport
    private readonly directDiffuseEnabled: boolean;

    /**
    C++'s two constructors: without `indirectIllumination`, the default
    schemes (`IndirectIlluminationModelUtil.DEFAULT_MODELS`). The shader
    keeps a copy of the composition, as the C++ member does.
    */
    public constructor(textureEnabled: boolean, bumpMapEnabled: boolean);
    public constructor(
        textureEnabled: boolean,
        bumpMapEnabled: boolean,
        indirectIllumination: IndirectIlluminationComposition,
    );
    public constructor(
        textureEnabled: boolean,
        bumpMapEnabled: boolean,
        indirectIllumination?: IndirectIlluminationComposition,
    ) {
        super();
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
            surfaceNormal = CookTorranceShader.computeBlinnPerturbedNormal(
                infoRef,
                surface.getNormalMap(),
                surfaceNormal,
            );
        }

        const normal: Vector3Dd = surfaceNormal.normalized();
        const normalX: number = normal.x();
        const normalY: number = normal.y();
        const normalZ: number = normal.z();
        const viewLength: number = Math.sqrt(viewX * viewX + viewY * viewY + viewZ * viewZ);
        if (viewLength <= CookTorranceShader.EPS) {
            return new Shader.LocalShadingResult(surfaceNormal, new ColorRgb(0.0, 0.0, 0.0));
        }
        const invViewLength: number = 1.0 / viewLength;
        const viewDirX: number = viewX * invViewLength;
        const viewDirY: number = viewY * invViewLength;
        const viewDirZ: number = viewZ * invViewLength;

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
            if (lightDirection.maxShadowDistance() <= VSDK.EPSILON) {
                continue;
            }
            const lightDirX: number = lightDirection.direction().x();
            const lightDirY: number = lightDirection.direction().y();
            const lightDirZ: number = lightDirection.direction().z();

            const lightSourceRay: Ray = new Ray(infoRef.getPoint(), lightDirection.direction());
            let attenuation: number = lightRef.evaluateLightResponseFactor(lightSourceRay);
            if (attenuation <= 0.0) {
                continue;
            }

            const shadowFactor: number = CookTorranceShader.shadowTransmittance(
                infoRef,
                lightDirX,
                lightDirY,
                lightDirZ,
                lightDirection.maxShadowDistance(),
                scene,
                workspaceRef,
            );
            if (shadowFactor <= 0.0) {
                continue;
            }
            attenuation *= shadowFactor;

            const ndotL: number = Math.max(0.0, normalX * lightDirX + normalY * lightDirY + normalZ * lightDirZ);
            if (ndotL <= 0.0) {
                continue;
            }

            const ndotV: number = Math.max(0.0, normalX * viewDirX + normalY * viewDirY + normalZ * viewDirZ);
            if (ndotV <= 0.0) {
                continue;
            }

            let halfX: number = lightDirX + viewDirX;
            let halfY: number = lightDirY + viewDirY;
            let halfZ: number = lightDirZ + viewDirZ;
            const halfLength: number = Math.sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
            if (halfLength <= CookTorranceShader.EPS) {
                continue;
            }
            const invHalfLength: number = 1.0 / halfLength;
            halfX *= invHalfLength;
            halfY *= invHalfLength;
            halfZ *= invHalfLength;
            const ndotH: number = Math.max(0.0, normalX * halfX + normalY * halfY + normalZ * halfZ);
            const vdotH: number = Math.max(0.0, viewDirX * halfX + viewDirY * halfY + viewDirZ * halfZ);

            /// OWN: released at the end of this function
            const params: _MicrofacetParams = CookTorranceShader.resolveMicrofacetParams(materialRef);
            const roughness: number = Math.max(CookTorranceShader.MIN_ROUGHNESS, params.getRoughness());
            const alpha: number = Math.max(
                CookTorranceShader.MIN_ROUGHNESS * CookTorranceShader.MIN_ROUGHNESS,
                params.getAlpha(),
            );

            const baseDiffuse: ColorRgb = materialRef.getDiffuseReference();
            let diffuseR: number = baseDiffuse.r();
            let diffuseG: number = baseDiffuse.g();
            let diffuseB: number = baseDiffuse.b();
            if (this.textureEnabled && textureRef !== null) {
                const textureColor: ColorRgb = CpuTextureSamplingConfig.sample(
                    textureRef,
                    infoRef.getU(),
                    1.0 - infoRef.getV(),
                )!;
                diffuseR *= textureColor.r();
                diffuseG *= textureColor.g();
                diffuseB *= textureColor.b();
            }

            const distribution: number = CookTorranceShader.beckmannDistribution(ndotH, roughness);
            const geometry: number = CookTorranceShader.smithSchlickGeometry(ndotV, ndotL, alpha);
            const fresnelPower: number = Math.pow(Math.max(0.0, 1.0 - vdotH), 5.0);
            const fresnelR: number = params.getFresnelF0().r() + (1.0 - params.getFresnelF0().r()) * fresnelPower;
            const fresnelG: number = params.getFresnelF0().g() + (1.0 - params.getFresnelF0().g()) * fresnelPower;
            const fresnelB: number = params.getFresnelF0().b() + (1.0 - params.getFresnelF0().b()) * fresnelPower;
            const denominator: number = Math.max(CookTorranceShader.EPS, 4.0 * ndotL * ndotV);

            const specR: number = (params.getKs() * distribution * geometry * fresnelR) / denominator;
            const specG: number = (params.getKs() * distribution * geometry * fresnelG) / denominator;
            const specB: number = (params.getKs() * distribution * geometry * fresnelB) / denominator;

            const directDiffuseR: number = this.directDiffuseEnabled ? params.getKd() * diffuseR * ndotL : 0.0;
            const directDiffuseG: number = this.directDiffuseEnabled ? params.getKd() * diffuseG * ndotL : 0.0;
            const directDiffuseB: number = this.directDiffuseEnabled ? params.getKd() * diffuseB * ndotL : 0.0;
            outR += attenuation * lightEmission.r() * (directDiffuseR + specR);
            outG += attenuation * lightEmission.g() * (directDiffuseG + specG);
            outB += attenuation * lightEmission.b() * (directDiffuseB + specB);
        }

        return new Shader.LocalShadingResult(surfaceNormal, new ColorRgb(outR, outG, outB));
    }

    /// BORROW: `materialRef`: valid during the call
    private static resolveMicrofacetParams(materialRef: SimpleMaterial): _MicrofacetParams {
        let roughness: number = CookTorranceShader.DEFAULT_ROUGHNESS;
        let alpha: number = roughness * roughness;
        let f0: ColorRgb = materialRef.getSpecularReference();
        let kd = 1.0;
        let ks = 1.0;

        if (materialRef instanceof MicroFacetedMaterial) {
            /// BORROW: parameter `materialRef`; valid in this function
            const microFacetedMaterialRef: MicroFacetedMaterial = materialRef;
            roughness = microFacetedMaterialRef.getRoughness();
            alpha = microFacetedMaterialRef.getAlpha();
            f0 = microFacetedMaterialRef.getFresnelF0();
            kd = microFacetedMaterialRef.getKd();
            ks = microFacetedMaterialRef.getKs();
        }
        return new _MicrofacetParams(roughness, alpha, f0, kd, ks);
    }

    private static beckmannDistribution(ndotH: number, roughness: number): number {
        if (ndotH <= 0.0) {
            return 0.0;
        }
        const ndotHSquared: number = ndotH * ndotH;
        const tanSquaredTheta: number = (1.0 - ndotHSquared) / Math.max(CookTorranceShader.EPS, ndotHSquared);
        const mSquared: number = roughness * roughness;
        const exponent: number = -tanSquaredTheta / Math.max(CookTorranceShader.EPS, mSquared);
        return (
            Math.exp(exponent) / (Math.PI * Math.max(CookTorranceShader.EPS, mSquared) * ndotHSquared * ndotHSquared)
        );
    }

    private static smithSchlickGeometry(ndotV: number, ndotL: number, alpha: number): number {
        const k: number = alpha * 0.5;
        const gV: number = ndotV / (ndotV * (1.0 - k) + k);
        const gL: number = ndotL / (ndotL * (1.0 - k) + k);
        return gV * gL;
    }

    /**
    Java also guards on `info.t == null` here. `RayHit.t` is a non-nullable
    `Vector3Dd` field in the TypeScript port (it is initialized to the zero
    vector and only ever reassigned to another vector), so that half of the
    guard is unreachable and is left out.
    */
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
            1.0 - infoRef.getV(),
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
        if (maxShadowDistance <= VSDK.EPSILON) {
            return 0.0;
        }
        const shadowOrigin: Vector3Dd = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON * lightDirX,
            infoRef.getPoint().y() + VSDK.EPSILON * lightDirY,
            infoRef.getPoint().z() + VSDK.EPSILON * lightDirZ,
        );
        const shadowDirection: Vector3Dd = new Vector3Dd(lightDirX, lightDirY, lightDirZ);
        const shadowRay: Ray = new Ray(shadowOrigin, shadowDirection);
        return ShadowTransmittance.evaluate(shadowRay, maxShadowDistance, scene, workspaceRef, false);
    }
}
