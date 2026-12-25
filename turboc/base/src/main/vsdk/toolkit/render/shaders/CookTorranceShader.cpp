#include <math.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/render/TraceWorkspace.h"
#include "vsdk/toolkit/render/shaders/CookTorranceShader.h"
#include "vsdk/toolkit/render/shaders/ShadowTransmittance.h"
#include "vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationQuery.h"
#include "vsdk/toolkit/environment/material/IndirectIlluminationModel.h"
#include "vsdk/toolkit/render/illumination/IndirectIlluminationSelector.h"
#include "vsdk/toolkit/common/Cpp98Support.h"
const double DEFAULT_ROUGHNESS = 0.35;
const double MIN_ROUGHNESS = 0.02;
const double EPS = 1e-8;

class LightDirection {
private:
    double x, y, z;
    double maxShadowDistance;

public:
    LightDirection() : x(0.0), y(0.0), z(0.0), maxShadowDistance(0.0) {}

    double getX() const { return x; }
    void setX(double value) { x = value; }
    double getY() const { return y; }
    void setY(double value) { y = value; }
    double getZ() const { return z; }
    void setZ(double value) { z = value; }
    double getMaxShadowDistance() const { return maxShadowDistance; }
    void setMaxShadowDistance(double value) { maxShadowDistance = value; }
};

class MicrofacetParams {
private:
    double roughness;
    double alpha;
    ColorRgb fresnelF0;
    double kd;
    double ks;

public:
    double getRoughness() const { return roughness; }
    void setRoughness(double value) { roughness = value; }
    double getAlpha() const { return alpha; }
    void setAlpha(double value) { alpha = value; }
    const ColorRgb& getFresnelF0() const { return fresnelF0; }
    void setFresnelF0(const ColorRgb& value) { fresnelF0 = value; }
    double getKd() const { return kd; }
    void setKd(double value) { kd = value; }
    double getKs() const { return ks; }
    void setKs(double value) { ks = value; }
};

/// BORROW: `infoRef`, `normalMapRef`: valid during the call; never deleted here.
static Vector3Dd computeBlinnPerturbedNormal(
    const RayHit* infoRef, NormalMap* normalMapRef, const Vector3Dd& surfaceNormal)
{
    if ( infoRef == 0 || normalMapRef == 0 ) return surfaceNormal;
    Vector3Dd normalVariation = CpuTextureSamplingConfig::sampleNormal(normalMapRef, infoRef->getU(), 1.0 - infoRef->getV());
    if ( normalVariation.length() <= VSDK::EPSILON ) return surfaceNormal;

    Vector3Dd baseNormal = surfaceNormal.normalized();
    Vector3Dd surfaceTangentU = (infoRef->getTangent().subtract(baseNormal.multiply(baseNormal.dotProduct(infoRef->getTangent())))).normalized();
    if ( surfaceTangentU.length() <= VSDK::EPSILON ) return surfaceNormal;

    Vector3Dd surfaceTangentV = baseNormal.crossProduct(surfaceTangentU).normalized();
    Vector3Dd nCrossPv = baseNormal.crossProduct(surfaceTangentV);
    Vector3Dd nCrossPu = baseNormal.crossProduct(surfaceTangentU);

    /// OWN: deleted in this function.
    Vector3Dd* bumpScalePtr = normalMapRef->getBumpMapScale();
    if ( bumpScalePtr == 0 ) return surfaceNormal;
    Vector3Dd bumpScale = *bumpScalePtr;
    delete bumpScalePtr;

    double nz = normalVariation.z();
    if ( Cpp98Support::abs(nz) <= VSDK::EPSILON ) nz = (nz < 0.0) ? -VSDK::EPSILON : VSDK::EPSILON;
    double derivativeFu = -2.0 * (bumpScale.z() / bumpScale.x()) * (normalVariation.x() / nz);
    double derivativeFv = -2.0 * (bumpScale.z() / bumpScale.y()) * (normalVariation.y() / nz);
    Vector3Dd normalPerturbation = nCrossPv.multiply(derivativeFu).subtract(nCrossPu.multiply(derivativeFv));
    return surfaceNormal.add(normalPerturbation).normalized();
}

static double beckmannDistribution(double ndotH, double roughness)
{
    if ( ndotH <= 0.0 ) return 0.0;
    double ndotHSquared = ndotH * ndotH;
    double tanSquaredTheta = (1.0 - ndotHSquared) / Math::max(EPS, ndotHSquared);
    double mSquared = roughness * roughness;
    double exponent = -tanSquaredTheta / Math::max(EPS, mSquared);
    return exp(exponent) / (M_PI * Math::max(EPS, mSquared) * ndotHSquared * ndotHSquared);
}

static double smithSchlickGeometry(double ndotV, double ndotL, double alpha)
{
    double k = alpha * 0.5;
    double gV = ndotV / (ndotV * (1.0 - k) + k);
    double gL = ndotL / (ndotL * (1.0 - k) + k);
    return gV * gL;
}

/// BORROW: `lightRef`, `infoRef`, `okRef`: valid during the call; never deleted here.
static LightDirection resolveLightDirection(const Light* lightRef, const RayHit* infoRef, BOOLEAN* okRef)
{
    *okRef = FALSE;
    LightDirection ld;
    if ( lightRef == 0 || infoRef == 0 ) return ld;
    Vector3Dd direction;
    double maxShadowDistance;
    lightRef->getDirectionAndDistance(infoRef->getPoint(), &direction, &maxShadowDistance);
    if ( maxShadowDistance <= VSDK::EPSILON ) return ld;
    ld.setX(direction.x()); ld.setY(direction.y()); ld.setZ(direction.z());
    ld.setMaxShadowDistance(maxShadowDistance);
    *okRef = TRUE;
    return ld;
}

/// BORROW: `infoRef`, `workspaceRef`: valid during the call; never deleted here.
static double shadowTransmittance(
    const RayHit* infoRef,
    double lightDirX, double lightDirY, double lightDirZ,
    double maxShadowDistance,
    const PreparedSimpleScene& scene,
    TraceWorkspace* workspaceRef)
{
    if ( maxShadowDistance <= VSDK::EPSILON ) return 0.0;
    Vector3Dd shadowOrigin(
        infoRef->getPoint().x() + VSDK::EPSILON * lightDirX,
        infoRef->getPoint().y() + VSDK::EPSILON * lightDirY,
        infoRef->getPoint().z() + VSDK::EPSILON * lightDirZ);
    Ray shadowRay(shadowOrigin, Vector3Dd(lightDirX, lightDirY, lightDirZ));
    return ShadowTransmittance::evaluate(shadowRay, maxShadowDistance, scene, workspaceRef, FALSE);
}

/// BORROW: `materialRef`: valid during the call; never deleted here.
static MicrofacetParams resolveMicrofacetParams(SimpleMaterial* materialRef)
{
    MicrofacetParams p;
    p.setRoughness(DEFAULT_ROUGHNESS);
    p.setAlpha(p.getRoughness() * p.getRoughness());
    p.setFresnelF0(materialRef->getSpecularReference());
    p.setKd(1.0);
    p.setKs(1.0);
    /// BORROW: parameter `materialRef`; valid in this function; never deleted here.
    MicroFacetedMaterial* mfRef = (materialRef != NULL && materialRef->instanceOf(MicroFacetedMaterial::CLASS) ? (MicroFacetedMaterial*)materialRef : NULL);
    if ( mfRef != 0 ) {
        p.setRoughness(mfRef->getRoughness());
        p.setAlpha(mfRef->getAlpha());
        p.setFresnelF0(mfRef->getFresnelF0());
        p.setKd(mfRef->getKd());
        p.setKs(mfRef->getKs());
    }
    return p;
}
CookTorranceShader::CookTorranceShader(BOOLEAN textureEnabledIn, BOOLEAN bumpMapEnabledIn)
    : textureEnabled(textureEnabledIn), bumpMapEnabled(bumpMapEnabledIn),
      indirectIllumination(IndirectIlluminationSelector::select((int)IndirectIlluminationModelUtil::DEFAULT_MODELS)),
      directDiffuseEnabled(TRUE)
{
}

CookTorranceShader::CookTorranceShader(BOOLEAN textureEnabledIn, BOOLEAN bumpMapEnabledIn,
    const IndirectIlluminationComposition& indirectIlluminationIn)
    : textureEnabled(textureEnabledIn), bumpMapEnabled(bumpMapEnabledIn),
      indirectIllumination(indirectIlluminationIn),
      directDiffuseEnabled(!indirectIlluminationIn.includesDirectDiffuse())
{
}

Shader::LocalShadingResult CookTorranceShader::shadeLocal(RayHit* infoRef,double viewX,double viewY,double viewZ,ArrayList<Light*>& lights,const PreparedSimpleScene& scene,const SurfaceAppearance& surface,TraceWorkspace* workspaceRef)
{
    /// BORROW: result of `SurfaceAppearance::getMaterial`; valid in this function; never deleted
    /// here.
    SimpleMaterial* materialRef = surface.getMaterial();
    Vector3Dd surfaceNormal = infoRef->getNormal();
    if ( bumpMapEnabled ) {
        surfaceNormal = computeBlinnPerturbedNormal(infoRef, surface.getNormalMap(), surfaceNormal);
    }

    Vector3Dd normal = surfaceNormal.normalized();
    double normalX = normal.x();
    double normalY = normal.y();
    double normalZ = normal.z();

    double viewLength = sqrt(viewX * viewX + viewY * viewY + viewZ * viewZ);
    if ( viewLength <= EPS ) return LocalShadingResult(surfaceNormal, ColorRgb(0.0, 0.0, 0.0));
    double invViewLength = 1.0 / viewLength;
    double viewDirX = viewX * invViewLength;
    double viewDirY = viewY * invViewLength;
    double viewDirZ = viewZ * invViewLength;

    // The ambient lights are the data of the indirect illumination schemes
    ColorRgb indirect = indirectIllumination.evaluateContribution(
        IndirectIlluminationQuery(lights, infoRef, surfaceNormal, materialRef, surface.getTexture()));
    double outR = indirect.r();
    double outG = indirect.g();
    double outB = indirect.b();

    for ( long int i = 0; i < lights.size(); i++ ) {
        /// BORROW: element of `lights`; valid in this function; never deleted here.
        Light* lightRef = lights.get(i);
        if ( lightRef == 0 || lightRef->isAmbient() ) continue;
        const ColorRgb& lightEmission = lightRef->getEmission();

        BOOLEAN ok = FALSE;
        LightDirection ld = resolveLightDirection(lightRef, infoRef, &ok);
        if ( !ok ) continue;

        Ray lightSourceRay(infoRef->getPoint(), Vector3Dd(ld.getX(), ld.getY(), ld.getZ()));
        double attenuation = lightRef->evaluateLightResponseFactor(&lightSourceRay);
        if ( attenuation <= 0.0 ) continue;
        double shadowFactor = shadowTransmittance(infoRef, ld.getX(), ld.getY(), ld.getZ(), ld.getMaxShadowDistance(), scene, workspaceRef);
        if ( shadowFactor <= 0.0 ) continue;
        attenuation *= shadowFactor;

        double ndotL = Math::max(0.0, normalX * ld.getX() + normalY * ld.getY() + normalZ * ld.getZ());
        if ( ndotL <= 0.0 ) continue;
        double ndotV = Math::max(0.0, normalX * viewDirX + normalY * viewDirY + normalZ * viewDirZ);
        if ( ndotV <= 0.0 ) continue;

        double halfX = ld.getX() + viewDirX;
        double halfY = ld.getY() + viewDirY;
        double halfZ = ld.getZ() + viewDirZ;
        double halfLength = sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
        if ( halfLength <= EPS ) continue;
        double invHalf = 1.0 / halfLength;
        halfX *= invHalf; halfY *= invHalf; halfZ *= invHalf;
        double ndotH = Math::max(0.0, normalX * halfX + normalY * halfY + normalZ * halfZ);
        double vdotH = Math::max(0.0, viewDirX * halfX + viewDirY * halfY + viewDirZ * halfZ);

        MicrofacetParams p = resolveMicrofacetParams(materialRef);
        double roughness = Math::max(MIN_ROUGHNESS, p.getRoughness());
        double alpha = Math::max(MIN_ROUGHNESS * MIN_ROUGHNESS, p.getAlpha());

        const ColorRgb& baseDiffuse = materialRef->getDiffuseReference();
        double diffuseR = baseDiffuse.r();
        double diffuseG = baseDiffuse.g();
        double diffuseB = baseDiffuse.b();
        if ( textureEnabled && surface.getTexture() != 0 ) {
            ColorRgb tc = CpuTextureSamplingConfig::sample(surface.getTexture(), infoRef->getU(), 1.0 - infoRef->getV());
            diffuseR *= tc.r();
            diffuseG *= tc.g();
            diffuseB *= tc.b();
        }

        double distribution = beckmannDistribution(ndotH, roughness);
        double geometry = smithSchlickGeometry(ndotV, ndotL, alpha);
        double fresnelPower = pow(Math::max(0.0, 1.0 - vdotH), 5.0);
        double fresnelR = p.getFresnelF0().r() + (1.0 - p.getFresnelF0().r()) * fresnelPower;
        double fresnelG = p.getFresnelF0().g() + (1.0 - p.getFresnelF0().g()) * fresnelPower;
        double fresnelB = p.getFresnelF0().b() + (1.0 - p.getFresnelF0().b()) * fresnelPower;
        double denominator = Math::max(EPS, 4.0 * ndotL * ndotV);

        double specR = p.getKs() * distribution * geometry * fresnelR / denominator;
        double specG = p.getKs() * distribution * geometry * fresnelG / denominator;
        double specB = p.getKs() * distribution * geometry * fresnelB / denominator;

        double directDiffuseR = directDiffuseEnabled ? p.getKd() * diffuseR * ndotL : 0.0;
        double directDiffuseG = directDiffuseEnabled ? p.getKd() * diffuseG * ndotL : 0.0;
        double directDiffuseB = directDiffuseEnabled ? p.getKd() * diffuseB * ndotL : 0.0;
        outR += attenuation * lightEmission.r() * (directDiffuseR + specR);
        outG += attenuation * lightEmission.g() * (directDiffuseG + specG);
        outB += attenuation * lightEmission.b() * (directDiffuseB + specB);
    }

    return LocalShadingResult(surfaceNormal, ColorRgb(outR, outG, outB));
}
