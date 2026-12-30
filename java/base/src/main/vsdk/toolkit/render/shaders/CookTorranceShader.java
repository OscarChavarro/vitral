//= References:                                                             =
//= [COOK1982] Cook, Robert L.; Torrance, Kenneth E. "A Reflectance Model   =
//= for Computer Graphics", ACM Transactions on Graphics, 1982.             =

package vsdk.toolkit.render.shaders;
import vsdk.toolkit.render.TraceWorkspace;

import java.util.List;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.light.Light;
import vsdk.toolkit.environment.light.Light.LightDirection;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.material.MicroFacetedMaterial;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SurfaceAppearance;
import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationQuery;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

public final class CookTorranceShader extends Shader {
    private static final double DEFAULT_ROUGHNESS = 0.35;
    private static final double MIN_ROUGHNESS = 0.02;
    private static final double EPS = 1e-8;

    private final boolean textureEnabled;
    private final boolean bumpMapEnabled;
    private final IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    private final boolean directDiffuseEnabled;

    public CookTorranceShader(boolean textureEnabled, boolean bumpMapEnabled)
    {
        this.textureEnabled = textureEnabled;
        this.bumpMapEnabled = bumpMapEnabled;
        this.indirectIllumination =
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.DEFAULT_MODELS);
        this.directDiffuseEnabled = true;
    }

    public CookTorranceShader(
        boolean textureEnabled,
        boolean bumpMapEnabled,
        IndirectIlluminationComposition indirectIllumination)
    {
        this.textureEnabled = textureEnabled;
        this.bumpMapEnabled = bumpMapEnabled;
        this.indirectIllumination = new IndirectIlluminationComposition(indirectIllumination);
        this.directDiffuseEnabled = !indirectIllumination.includesDirectDiffuse();
    }

    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `workspaceRef`: valid during the call.
    @Override
    public LocalShadingResult shadeLocal(
        RayHit infoRef,
        double viewX,
        double viewY,
        double viewZ,
        List<Light> lights,
        PreparedSimpleScene scene,
        SurfaceAppearance surface,
        TraceWorkspace workspaceRef)
    {
        /// BORROW: result of `SurfaceAppearance.getMaterial`; valid in this method.
        SimpleMaterial materialRef = surface.getMaterial();
        Vector3Dd surfaceNormal = infoRef.getNormal();
        if ( bumpMapEnabled ) {
            surfaceNormal = computeBlinnPerturbedNormal(infoRef, surface.getNormalMap(), surfaceNormal);
        }

        Vector3Dd normal = surfaceNormal.normalized();
        double normalX = normal.x();
        double normalY = normal.y();
        double normalZ = normal.z();
        double viewLength = Math.sqrt(viewX * viewX + viewY * viewY + viewZ * viewZ);
        if ( viewLength <= EPS ) {
            return new LocalShadingResult(surfaceNormal, new ColorRgb(0.0, 0.0, 0.0));
        }
        double invViewLength = 1.0 / viewLength;
        double viewDirX = viewX * invViewLength;
        double viewDirY = viewY * invViewLength;
        double viewDirZ = viewZ * invViewLength;

        // The ambient lights are the data of the indirect illumination schemes
        ColorRgb indirect = indirectIllumination.evaluateContribution(
            new IndirectIlluminationQuery(lights, infoRef, surfaceNormal, materialRef, surface.getTexture()));
        double outR = indirect.r();
        double outG = indirect.g();
        double outB = indirect.b();
        for ( int i = 0; i < lights.size(); i++ ) {
            /// BORROW: element of `lights`; valid in this method.
            Light lightRef = lights.get(i);
            if ( lightRef.isAmbient() ) {
                continue;
            }
            ColorRgb lightEmission = lightRef.getEmission();

            LightDirection lightDirection = lightRef.getDirectionAndDistance(infoRef.getPoint());
            if ( lightDirection.maxShadowDistance() <= VSDK.EPSILON ) {
                continue;
            }
            double lightDirX = lightDirection.direction().x();
            double lightDirY = lightDirection.direction().y();
            double lightDirZ = lightDirection.direction().z();

            Ray lightSourceRay = new Ray(infoRef.getPoint(), lightDirection.direction());
            double attenuation = lightRef.evaluateLightResponseFactor(lightSourceRay);
            if ( attenuation <= 0.0 ) {
                continue;
            }

            double shadowFactor = shadowTransmittance(
                infoRef,
                lightDirX,
                lightDirY,
                lightDirZ,
                lightDirection.maxShadowDistance(),
                scene,
                workspaceRef);
            if ( shadowFactor <= 0.0 ) {
                continue;
            }
            attenuation *= shadowFactor;

            double ndotL = Math.max(0.0, normalX * lightDirX + normalY * lightDirY + normalZ * lightDirZ);
            if ( ndotL <= 0.0 ) {
                continue;
            }

            double ndotV = Math.max(0.0, normalX * viewDirX + normalY * viewDirY + normalZ * viewDirZ);
            if ( ndotV <= 0.0 ) {
                continue;
            }

            double halfX = lightDirX + viewDirX;
            double halfY = lightDirY + viewDirY;
            double halfZ = lightDirZ + viewDirZ;
            double halfLength = Math.sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
            if ( halfLength <= EPS ) {
                continue;
            }
            double invHalfLength = 1.0 / halfLength;
            halfX *= invHalfLength;
            halfY *= invHalfLength;
            halfZ *= invHalfLength;
            double ndotH = Math.max(0.0, normalX * halfX + normalY * halfY + normalZ * halfZ);
            double vdotH = Math.max(0.0, viewDirX * halfX + viewDirY * halfY + viewDirZ * halfZ);

            MicrofacetParams params = resolveMicrofacetParams(materialRef);
            double roughness = Math.max(MIN_ROUGHNESS, params.roughness);
            double alpha = Math.max(MIN_ROUGHNESS * MIN_ROUGHNESS, params.alpha);

            ColorRgb baseDiffuse = materialRef.getDiffuseReference();
            double diffuseR = baseDiffuse.r();
            double diffuseG = baseDiffuse.g();
            double diffuseB = baseDiffuse.b();
            if ( textureEnabled && surface.getTexture() != null ) {
                ColorRgb textureColor =
                    CpuTextureSamplingConfig.sample(surface.getTexture(), infoRef.getU(), 1.0 - infoRef.getV());
                diffuseR *= textureColor.r();
                diffuseG *= textureColor.g();
                diffuseB *= textureColor.b();
            }

            double distribution = beckmannDistribution(ndotH, roughness);
            double geometry = smithSchlickGeometry(ndotV, ndotL, alpha);
            double fresnelPower = Math.pow(Math.max(0.0, 1.0 - vdotH), 5.0);
            double fresnelR =
                params.fresnelF0.r() + (1.0 - params.fresnelF0.r()) * fresnelPower;
            double fresnelG =
                params.fresnelF0.g() + (1.0 - params.fresnelF0.g()) * fresnelPower;
            double fresnelB =
                params.fresnelF0.b() + (1.0 - params.fresnelF0.b()) * fresnelPower;
            double denominator = Math.max(EPS, 4.0 * ndotL * ndotV);

            double specR = params.ks * distribution * geometry * fresnelR / denominator;
            double specG = params.ks * distribution * geometry * fresnelG / denominator;
            double specB = params.ks * distribution * geometry * fresnelB / denominator;

            double directDiffuseR = directDiffuseEnabled ? params.kd * diffuseR * ndotL : 0.0;
            double directDiffuseG = directDiffuseEnabled ? params.kd * diffuseG * ndotL : 0.0;
            double directDiffuseB = directDiffuseEnabled ? params.kd * diffuseB * ndotL : 0.0;
            outR += attenuation * lightEmission.r() * (directDiffuseR + specR);
            outG += attenuation * lightEmission.g() * (directDiffuseG + specG);
            outB += attenuation * lightEmission.b() * (directDiffuseB + specB);
        }

        return new LocalShadingResult(surfaceNormal, new ColorRgb(outR, outG, outB));
    }

    /// BORROW: `materialRef`: valid during the call.
    private static MicrofacetParams resolveMicrofacetParams(SimpleMaterial materialRef)
    {
        double roughness = DEFAULT_ROUGHNESS;
        double alpha = roughness * roughness;
        ColorRgb f0 = materialRef.getSpecularReference();
        double kd = 1.0;
        double ks = 1.0;

        if ( materialRef instanceof MicroFacetedMaterial microFacetedMaterial ) {
            roughness = microFacetedMaterial.getRoughness();
            alpha = microFacetedMaterial.getAlpha();
            f0 = microFacetedMaterial.getFresnelF0();
            kd = microFacetedMaterial.getKd();
            ks = microFacetedMaterial.getKs();
        }
        return new MicrofacetParams(roughness, alpha, f0, kd, ks);
    }

    private static double beckmannDistribution(double ndotH, double roughness)
    {
        if ( ndotH <= 0.0 ) {
            return 0.0;
        }
        double ndotHSquared = ndotH * ndotH;
        double tanSquaredTheta = (1.0 - ndotHSquared) / Math.max(EPS, ndotHSquared);
        double mSquared = roughness * roughness;
        double exponent = -tanSquaredTheta / Math.max(EPS, mSquared);
        return Math.exp(exponent) /
               (Math.PI * Math.max(EPS, mSquared) * ndotHSquared * ndotHSquared);
    }

    private static double smithSchlickGeometry(double ndotV, double ndotL, double alpha)
    {
        double k = alpha * 0.5;
        double gV = ndotV / (ndotV * (1.0 - k) + k);
        double gL = ndotL / (ndotL * (1.0 - k) + k);
        return gV * gL;
    }

    /// BORROW: `infoRef`, `normalMapRef`: valid during the call.
    private static Vector3Dd computeBlinnPerturbedNormal(
        RayHit infoRef,
        NormalMap normalMapRef,
        Vector3Dd surfaceNormal)
    {
        if ( normalMapRef == null || infoRef.getTangent() == null ) {
            return surfaceNormal;
        }
        Vector3Dd normalVariation =
            CpuTextureSamplingConfig.sampleNormal(normalMapRef, infoRef.getU(), 1.0 - infoRef.getV());
        if ( normalVariation == null ) {
            return surfaceNormal;
        }

        Vector3Dd baseNormal = surfaceNormal.normalized();
        Vector3Dd surfaceTangentU = infoRef.getTangent().subtract(
            baseNormal.multiply(baseNormal.dotProduct(infoRef.getTangent()))).normalized();
        Vector3Dd surfaceTangentV = baseNormal.crossProduct(surfaceTangentU).normalized();
        Vector3Dd nCrossPv = baseNormal.crossProduct(surfaceTangentV);
        Vector3Dd nCrossPu = baseNormal.crossProduct(surfaceTangentU);

        Vector3Dd bumpScale = normalMapRef.getBumpMapScale();
        double nz = normalVariation.z();
        if ( Math.abs(nz) <= VSDK.EPSILON ) {
            nz = (nz < 0) ? -VSDK.EPSILON : VSDK.EPSILON;
        }

        double derivativeFu =
            -2.0 * (bumpScale.z() / bumpScale.x()) * (normalVariation.x() / nz);
        double derivativeFv =
            -2.0 * (bumpScale.z() / bumpScale.y()) * (normalVariation.y() / nz);
        Vector3Dd normalPerturbation =
            nCrossPv.multiply(derivativeFu).subtract(nCrossPu.multiply(derivativeFv));
        return surfaceNormal.add(normalPerturbation).normalized();
    }

    private record MicrofacetParams(
        double roughness,
        double alpha,
        ColorRgb fresnelF0,
        double kd,
        double ks)
    {
    }

    /// BORROW: `infoRef`, `workspaceRef`: valid during the call.
    private static double shadowTransmittance(
        RayHit infoRef,
        double lightDirX,
        double lightDirY,
        double lightDirZ,
        double maxShadowDistance,
        PreparedSimpleScene scene,
        TraceWorkspace workspaceRef)
    {
        if ( maxShadowDistance <= VSDK.EPSILON ) {
            return 0.0;
        }
        Vector3Dd shadowOrigin = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON * lightDirX,
            infoRef.getPoint().y() + VSDK.EPSILON * lightDirY,
            infoRef.getPoint().z() + VSDK.EPSILON * lightDirZ);
        Vector3Dd shadowDirection = new Vector3Dd(lightDirX, lightDirY, lightDirZ);
        Ray shadowRay = new Ray(shadowOrigin, shadowDirection);
        return ShadowTransmittance.evaluate(
            shadowRay, maxShadowDistance, scene, workspaceRef, false);
    }
}
