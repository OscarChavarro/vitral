#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
#include "vsdk/toolkit/render/shaders/LightingShader.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"
/// BORROW: `infoRef`, `normalMapRef`: valid during the call; never deleted here.
static Vector3Dd computeBlinnPerturbedNormal(
    const RayHit* infoRef, NormalMap* normalMapRef, const Vector3Dd& surfaceNormal)
{
    if ( infoRef == 0 || normalMapRef == 0 ) {
        return surfaceNormal;
    }

    Vector3Dd normalVariation =
        CpuTextureSamplingConfig::sampleNormal(normalMapRef, infoRef->getU(), 1.0 - infoRef->getV());
    if ( normalVariation.length() <= VSDK::EPSILON ) {
        return surfaceNormal;
    }

    Vector3Dd baseNormal = surfaceNormal.normalized();
    Vector3Dd surfaceTangentU = (infoRef->getTangent().subtract(baseNormal.multiply(baseNormal.dotProduct(infoRef->getTangent())))).normalized();
    if ( surfaceTangentU.length() <= VSDK::EPSILON ) {
        return surfaceNormal;
    }

    Vector3Dd surfaceTangentV = baseNormal.crossProduct(surfaceTangentU).normalized();
    Vector3Dd nCrossPv = baseNormal.crossProduct(surfaceTangentV);
    Vector3Dd nCrossPu = baseNormal.crossProduct(surfaceTangentU);

    /// OWN: deleted in this function.
    Vector3Dd* bumpScalePtr = normalMapRef->getBumpMapScale();
    if ( bumpScalePtr == 0 ) {
        return surfaceNormal;
    }
    Vector3Dd bumpScale = *bumpScalePtr;
    delete bumpScalePtr;

    if ( Cpp98Support::abs(bumpScale.x()) <= VSDK::EPSILON || Cpp98Support::abs(bumpScale.y()) <= VSDK::EPSILON ) {
        return surfaceNormal;
    }

    double nz = normalVariation.z();
    if ( Cpp98Support::abs(nz) <= VSDK::EPSILON ) {
        nz = (nz < 0.0) ? -VSDK::EPSILON : VSDK::EPSILON;
    }

    double derivativeFu =
        -2.0 * (bumpScale.z() / bumpScale.x()) * (normalVariation.x() / nz);
    double derivativeFv =
        -2.0 * (bumpScale.z() / bumpScale.y()) * (normalVariation.y() / nz);
    Vector3Dd normalPerturbation =
        nCrossPv.multiply(derivativeFu).subtract(nCrossPu.multiply(derivativeFv));

    return surfaceNormal.add(normalPerturbation).normalized();
}

LightingShader::LightingShader(BOOLEAN specularEnabledIn, BOOLEAN textureEnabledIn, BOOLEAN bumpMapEnabledIn)
    : specularEnabled(specularEnabledIn), textureEnabled(textureEnabledIn), bumpMapEnabled(bumpMapEnabledIn),
      indirectIllumination(IndirectIlluminationSelector::select((int)IndirectIlluminationModelUtil::DEFAULT_MODELS)),
      directDiffuseEnabled(TRUE)
{
}

LightingShader::LightingShader(BOOLEAN specularEnabledIn, BOOLEAN textureEnabledIn, BOOLEAN bumpMapEnabledIn,
    const IndirectIlluminationComposition& indirectIlluminationIn)
    : specularEnabled(specularEnabledIn), textureEnabled(textureEnabledIn), bumpMapEnabled(bumpMapEnabledIn),
      indirectIllumination(indirectIlluminationIn),
      directDiffuseEnabled(!indirectIlluminationIn.includesDirectDiffuse())
{
}

Shader::LocalShadingResult LightingShader::shadeLocal(
    RayHit* infoRef, double viewX, double viewY, double viewZ,
    ArrayList<Light*>& lights, const PreparedSimpleScene& scene,
    const SurfaceAppearance& surface, TraceWorkspace* workspaceRef)
{
    /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never deleted
    /// here.
    SimpleMaterial* materialRef = surface.getMaterial();
    Vector3Dd surfaceNormal = infoRef->getNormal();
    if ( bumpMapEnabled ) {
        surfaceNormal = computeBlinnPerturbedNormal(infoRef, surface.getNormalMap(), surfaceNormal);
    }

    double nx = surfaceNormal.x();
    double ny = surfaceNormal.y();
    double nz = surfaceNormal.z();

    // The ambient lights are the data of the indirect illumination schemes
    ColorRgb indirect = indirectIllumination.evaluateContribution(
        IndirectIlluminationQuery(lights, infoRef, surfaceNormal, materialRef, surface.getTexture()));
    double outR = indirect.r(), outG = indirect.g(), outB = indirect.b();

    for ( long int i = 0; i < lights.size(); i++ ) {
        /// BORROW: element of `lights`; valid in this function; never deleted here.
        Light* lightRef = lights.get(i);
        if ( lightRef == 0 || lightRef->isAmbient() ) continue;
        const ColorRgb& lightEmission = lightRef->getEmission();

        Vector3Dd direction;
        double maxShadowDistance;
        lightRef->getDirectionAndDistance(infoRef->getPoint(), &direction, &maxShadowDistance);
        if ( maxShadowDistance <= VSDK::EPSILON ) continue;
        double lx = direction.x();
        double ly = direction.y();
        double lz = direction.z();

        Vector3Dd shadowOrigin(
            infoRef->getPoint().x() + VSDK::EPSILON * lx,
            infoRef->getPoint().y() + VSDK::EPSILON * ly,
            infoRef->getPoint().z() + VSDK::EPSILON * lz);
        Ray shadowRay(shadowOrigin, Vector3Dd(lx, ly, lz));

        double attenuation = lightRef->evaluateLightResponseFactor(&shadowRay);
        if ( attenuation <= 0.0 ) continue;

        double shadowFactor = ShadowTransmittance::evaluate(
            shadowRay, maxShadowDistance, scene, workspaceRef, TRUE);
        if ( shadowFactor <= 0.0 ) continue;
        attenuation *= shadowFactor;

        double lambert = nx*lx + ny*ly + nz*lz;
        if ( lambert <= 0 ) continue;

        if ( directDiffuseEnabled ) {
            ColorRgb diffuse = materialRef->getDiffuseReference();
            double dr = diffuse.r(), dg = diffuse.g(), db = diffuse.b();
            if ( textureEnabled && surface.getTexture() != 0 ) {
                ColorRgb tc = CpuTextureSamplingConfig::sample(surface.getTexture(), infoRef->getU(), 1 - infoRef->getV());
                dr *= tc.r(); dg *= tc.g(); db *= tc.b();
            }

            outR += attenuation * lambert * dr * lightEmission.r();
            outG += attenuation * lambert * dg * lightEmission.g();
            outB += attenuation * lambert * db * lightEmission.b();
        }

        if ( specularEnabled ) {
            const ColorRgb& specular = materialRef->getSpecularReference();
            double spec = viewX*(2*lambert*nx-lx) + viewY*(2*lambert*ny-ly) + viewZ*(2*lambert*nz-lz);
            if ( spec > 0 ) {
                spec = ((specular.r()+specular.g()+specular.b())/3.0) * pow(spec, materialRef->getPhongExponent());
                outR += attenuation * spec*lightEmission.r();
                outG += attenuation * spec*lightEmission.g();
                outB += attenuation * spec*lightEmission.b();
            }
        }
    }

    return LocalShadingResult(surfaceNormal, ColorRgb(outR, outG, outB));
}
