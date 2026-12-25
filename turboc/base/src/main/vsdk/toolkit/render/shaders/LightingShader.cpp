#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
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
static Vector3Dd computeBlinnPerturbedNormal(
    const RayHit* info, NormalMap* normalMap, const Vector3Dd& surfaceNormal)
{
    if ( info == 0 || normalMap == 0 ) {
        return surfaceNormal;
    }

    Vector3Dd normalVariation =
        CpuTextureSamplingConfig::sampleNormal(normalMap, info->getU(), 1.0 - info->getV());
    if ( normalVariation.length() <= VSDK::EPSILON ) {
        return surfaceNormal;
    }

    Vector3Dd baseNormal = surfaceNormal.normalized();
    Vector3Dd surfaceTangentU = (info->getTangent().subtract(baseNormal.multiply(baseNormal.dotProduct(info->getTangent())))).normalized();
    if ( surfaceTangentU.length() <= VSDK::EPSILON ) {
        return surfaceNormal;
    }

    Vector3Dd surfaceTangentV = baseNormal.crossProduct(surfaceTangentU).normalized();
    Vector3Dd nCrossPv = baseNormal.crossProduct(surfaceTangentV);
    Vector3Dd nCrossPu = baseNormal.crossProduct(surfaceTangentU);

    Vector3Dd* bumpScalePtr = normalMap->getBumpMapScale();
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
    RayHit* info, double viewX, double viewY, double viewZ,
    ArrayList<Light*>& lights, const PreparedSimpleScene& scene,
    const SurfaceAppearance& surface, TraceWorkspace* workspace)
{
    SimpleMaterial* material = surface.getMaterial();
    Vector3Dd surfaceNormal = info->getNormal();
    if ( bumpMapEnabled ) {
        surfaceNormal = computeBlinnPerturbedNormal(info, surface.getNormalMap(), surfaceNormal);
    }

    double nx = surfaceNormal.x();
    double ny = surfaceNormal.y();
    double nz = surfaceNormal.z();

    // The ambient lights are the data of the indirect illumination schemes
    ColorRgb indirect = indirectIllumination.evaluateContribution(
        IndirectIlluminationQuery(lights, info, surfaceNormal, material, surface.getTexture()));
    double outR = indirect.r(), outG = indirect.g(), outB = indirect.b();

    for ( long int i = 0; i < lights.size(); i++ ) {
        Light* light = lights.get(i);
        if ( light == 0 || light->isAmbient() ) continue;
        const ColorRgb& lightEmission = light->getEmission();

        Vector3Dd direction;
        double maxShadowDistance;
        light->getDirectionAndDistance(info->getPoint(), &direction, &maxShadowDistance);
        if ( maxShadowDistance <= VSDK::EPSILON ) continue;
        double lx = direction.x();
        double ly = direction.y();
        double lz = direction.z();

        Vector3Dd shadowOrigin(
            info->getPoint().x() + VSDK::EPSILON * lx,
            info->getPoint().y() + VSDK::EPSILON * ly,
            info->getPoint().z() + VSDK::EPSILON * lz);
        Ray shadowRay(shadowOrigin, Vector3Dd(lx, ly, lz));

        double attenuation = light->evaluateLightResponseFactor(&shadowRay);
        if ( attenuation <= 0.0 ) continue;

        double shadowFactor = ShadowTransmittance::evaluate(
            shadowRay, maxShadowDistance, scene, workspace, TRUE);
        if ( shadowFactor <= 0.0 ) continue;
        attenuation *= shadowFactor;

        double lambert = nx*lx + ny*ly + nz*lz;
        if ( lambert <= 0 ) continue;

        if ( directDiffuseEnabled ) {
            ColorRgb diffuse = material->getDiffuseReference();
            double dr = diffuse.r(), dg = diffuse.g(), db = diffuse.b();
            if ( textureEnabled && surface.getTexture() != 0 ) {
                ColorRgb tc = CpuTextureSamplingConfig::sample(surface.getTexture(), info->getU(), 1 - info->getV());
                dr *= tc.r(); dg *= tc.g(); db *= tc.b();
            }

            outR += attenuation * lambert * dr * lightEmission.r();
            outG += attenuation * lambert * dg * lightEmission.g();
            outB += attenuation * lambert * db * lightEmission.b();
        }

        if ( specularEnabled ) {
            const ColorRgb& specular = material->getSpecularReference();
            double spec = viewX*(2*lambert*nx-lx) + viewY*(2*lambert*ny-ly) + viewZ*(2*lambert*nz-lz);
            if ( spec > 0 ) {
                spec = ((specular.r()+specular.g()+specular.b())/3.0) * pow(spec, material->getPhongExponent());
                outR += attenuation * spec*lightEmission.r();
                outG += attenuation * spec*lightEmission.g();
                outB += attenuation * spec*lightEmission.b();
            }
        }
    }

    return LocalShadingResult(surfaceNormal, ColorRgb(outR, outG, outB));
}
