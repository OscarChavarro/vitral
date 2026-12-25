#ifndef __PUSH_CONSTANT_RAY_BUILDER__
#define __PUSH_CONSTANT_RAY_BUILDER__

#include "model/GlobalUniforms.h"
#include "model/PushConstantRaster.h"
#include "model/PushConstantRay.h"
#include "model/RaytracingSettings.h"
#include "render/common/BeerLambertPresetMapper.h"

/**
`PushConstantRay` of a frame, the same for every backend: background,
light, camera, bounces (limited to what the backend supports) and
Beer-Lambert absorption.
*/
class PushConstantRayBuilder {
  public:
    static PushConstantRay
    build(const Vector4Df &clearColor, const PushConstantRaster &light,
        const GlobalUniforms &camera, const RaytracingSettings &settings,
        int maxSupportedBounces)
    {
        const Vector3Df absorption = BeerLambertPresetMapper::baseCoeffForPreset(
            settings.beerLambertPreset).multiply(settings.beerLambertDensity);
        int bounces = settings.bounces;
        if (bounces < 0) {
            bounces = 0;
        }
        if (bounces > maxSupportedBounces) {
            bounces = maxSupportedBounces;
        }

        PushConstantRay pushConstant;
        pushConstant.clearColor = clearColor;
        pushConstant.lightPosition = light.lightPosition;
        pushConstant.lightIntensity = light.lightIntensity;
        pushConstant.lightType = light.lightType;
        pushConstant.maxBounces = bounces;
        pushConstant.absorptionAndBeer = Vector4Df(absorption.x(),
            absorption.y(), absorption.z(),
            settings.beerLambertEnabled ? 1.0f : 0.0f);
        pushConstant.setCamera(camera);
        return pushConstant;
    }
};

#endif
