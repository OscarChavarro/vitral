//= References:                                                             =
//= [BLIN1978b] Blinn, James F. "Simulation of wrinkled surfaces", SIGGRAPH =
//=          proceedings, 1978.                                             =
//= [FOLE1992] Foley, vanDam, Feiner, Hughes. "Computer Graphics,           =
//=          principles and practice" - second edition, Addison Wesley,     =
//=          1992.                                                          =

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
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.scene.PreparedSimpleScene;
import vsdk.toolkit.environment.scene.SurfaceAppearance;
import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.media.image.NormalMap;
import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationQuery;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

/**
Heuristic Whitted model [WHIT1980] over the direct lights of the scene
(diffuse and, optionally, specular, with shadow rays), plus the indirect
illumination of an `IndirectIlluminationComposition` (by default, the
constant ambient term).
*/
public abstract class LightingShader extends Shader {
    private final boolean specularEnabled;
    private final boolean textureEnabled;
    private final boolean bumpMapEnabled;
    private final IndirectIlluminationComposition indirectIllumination;
    // False when the indirect illumination already carries the direct diffuse transport
    private final boolean directDiffuseEnabled;

    protected LightingShader(
        boolean specularEnabled,
        boolean textureEnabled,
        boolean bumpMapEnabled)
    {
        this.specularEnabled = specularEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMapEnabled = bumpMapEnabled;
        this.indirectIllumination =
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.DEFAULT_MODELS);
        this.directDiffuseEnabled = true;
    }

    protected LightingShader(
        boolean specularEnabled,
        boolean textureEnabled,
        boolean bumpMapEnabled,
        IndirectIlluminationComposition indirectIllumination)
    {
        this.specularEnabled = specularEnabled;
        this.textureEnabled = textureEnabled;
        this.bumpMapEnabled = bumpMapEnabled;
        this.indirectIllumination = new IndirectIlluminationComposition(indirectIllumination);
        this.directDiffuseEnabled = !indirectIllumination.includesDirectDiffuse();
    }

    /// BORROW: `infoRef`: kept in attribute `hitRef` (see its owner).
    /// BORROW: `workspaceRef`: valid during the call.
    @Override
    public final LocalShadingResult shadeLocal(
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

        double normalX = surfaceNormal.x();
        double normalY = surfaceNormal.y();
        double normalZ = surfaceNormal.z();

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
            double maxShadowDistance = lightDirection.maxShadowDistance();
            if ( maxShadowDistance <= VSDK.EPSILON ) {
                continue;
            }
            double lx = lightDirection.direction().x();
            double ly = lightDirection.direction().y();
            double lz = lightDirection.direction().z();

            Vector3Dd shadowDirection = new Vector3Dd(lx, ly, lz);
            Ray lightSourceRay = new Ray(infoRef.getPoint(), shadowDirection);
            double attenuation = lightRef.evaluateLightResponseFactor(lightSourceRay);
            if ( attenuation <= 0.0 ) {
                continue;
            }

            double shadowFactor = shadowTransmittance(
                infoRef,
                lx,
                ly,
                lz,
                maxShadowDistance,
                scene,
                workspaceRef);
            if ( shadowFactor <= 0.0 ) {
                continue;
            }
            attenuation *= shadowFactor;

            double lambert = normalX*lx + normalY*ly + normalZ*lz;
            if ( lambert <= 0 ) {
                continue;
            }

            if ( directDiffuseEnabled ) {
                ColorRgb diffuse = materialRef.getDiffuseReference();
                double diffuseR = diffuse.r();
                double diffuseG = diffuse.g();
                double diffuseB = diffuse.b();

                if ( textureEnabled && surface.getTexture() != null ) {
                    ColorRgb textureColor =
                        CpuTextureSamplingConfig.sample(surface.getTexture(), infoRef.getU(), 1-infoRef.getV());
                    diffuseR *= textureColor.r();
                    diffuseG *= textureColor.g();
                    diffuseB *= textureColor.b();
                }

                if ( (diffuseR + diffuseG + diffuseB) > 0 ) {
                    outR += attenuation*lambert*diffuseR*lightEmission.r();
                    outG += attenuation*lambert*diffuseG*lightEmission.g();
                    outB += attenuation*lambert*diffuseB*lightEmission.b();
                }
            }
            if ( !specularEnabled ) {
                continue;
            }

            ColorRgb specular = materialRef.getSpecularReference();
            if ( (specular.r() + specular.g() + specular.b()) <= 0 ) {
                continue;
            }

            double twoLambert = 2*lambert;
            double reflectedViewX = twoLambert*normalX - lx;
            double reflectedViewY = twoLambert*normalY - ly;
            double reflectedViewZ = twoLambert*normalZ - lz;
            double spec =
                viewX*reflectedViewX +
                viewY*reflectedViewY +
                viewZ*reflectedViewZ;
            if ( spec > 0 ) {
                spec = ((specular.r() + specular.g() + specular.b())/3)*(
                    Math.pow(spec, materialRef.getPhongExponent()));
                outR += attenuation*spec*lightEmission.r();
                outG += attenuation*spec*lightEmission.g();
                outB += attenuation*spec*lightEmission.b();
            }
        }

        return new LocalShadingResult(surfaceNormal, new ColorRgb(outR, outG, outB));
    }

    /// BORROW: `infoRef`, `sceneRef`, `workspaceRef`: valid during the call.
    private static double shadowTransmittance(
        RayHit infoRef,
        double lightDirX,
        double lightDirY,
        double lightDirZ,
        double maxShadowDistance,
        PreparedSimpleScene sceneRef,
        TraceWorkspace workspaceRef)
    {
        Vector3Dd shadowOrigin = new Vector3Dd(
            infoRef.getPoint().x() + VSDK.EPSILON * lightDirX,
            infoRef.getPoint().y() + VSDK.EPSILON * lightDirY,
            infoRef.getPoint().z() + VSDK.EPSILON * lightDirZ);
        Vector3Dd shadowDirection = new Vector3Dd(lightDirX, lightDirY, lightDirZ);
        Ray shadowRay = new Ray(shadowOrigin, shadowDirection);
        return ShadowTransmittance.evaluate(
            shadowRay, maxShadowDistance, sceneRef, workspaceRef, true);
    }

    /// BORROW: `infoRef`, `normalMapRef`: valid during the call.
    private static Vector3Dd computeBlinnPerturbedNormal(
        RayHit infoRef,
        NormalMap normalMapRef,
        Vector3Dd surfaceNormal)
    {
        if ( normalMapRef == null ) {
            return surfaceNormal;
        }
        Vector3Dd normalVariation =
            CpuTextureSamplingConfig.sampleNormal(normalMapRef, infoRef.getU(), 1-infoRef.getV());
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

}
