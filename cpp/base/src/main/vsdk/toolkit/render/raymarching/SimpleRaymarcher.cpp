#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersectorFactory.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

RaymarchingConfiguration SimpleRaymarcher::forCamera(const RaymarchingConfiguration& configuration,
    const CameraSnapshot& camera)
{
    RaymarchingConfiguration result = configuration;
    result.setEye(camera.getEyePosition());
    if ( configuration.getClarityProportion() > 0 ) {
        return result;
    }
    // Two neighbor pixels at the center of the image: they separate in direction or in origin
    const CameraRaySampler sampler(camera);
    const double x = camera.getViewportXSize() / 2;
    const double y = camera.getViewportYSize() / 2;
    const Ray a = sampler.generateRay(x, y);
    const Ray b = sampler.generateRay(x + 1, y);
    const double fraction = configuration.getMethod() == RaymarchingMethod::ENHANCED_SPHERE_TRACING ?
        ENHANCED_PIXEL_FRACTION : PIXEL_FRACTION;
    const double angle = b.getDirection().subtract(a.getDirection()).length();
    if ( angle > 0 ) {
        result.setClarityProportion(fraction * angle);
    }
    else {
        result.setClarityProportion(fraction * b.getOrigin().subtract(a.getOrigin()).length());
        result.setClarityExponent(0);
    }
    return result;
}

void SimpleRaymarcher::prepareSignedDistances(java::ArrayList<SimpleBody*>& bodies,
    const RaymarchingConfiguration& configuration)
{
    for ( long int i = 0; i < bodies.size(); i++ ) {
        if ( bodies.get(i) != nullptr ) {
            bodies.get(i)->prepareSignedDistance(configuration.getRegionLevels());
        }
    }
}

void SimpleRaymarcher::execute(RGBImageUncompressed* inoutImageRef, const RendererConfiguration* qualityRef,
    SimpleSceneSnapshot* sceneSnapshotRef, ProgressMonitor* reportRef, ZBuffer* outDepthRef, DepthBufferMode depthMode)
{
    prepareSignedDistances(sceneSnapshotRef->getSimpleBodies(), configuration);
    sceneSnapshotRef->prepare();
    const RaymarchingIntersectorFactory factory(forCamera(configuration, *sceneSnapshotRef->getCameraSnapshot()),
        *sceneSnapshotRef->getPreparedScene());
    SimpleRaytracer renderer(&factory);
    renderer.setShadowsEnabled(shadowsEnabled);
    renderer.setReflectionEnabled(reflectionEnabled);
    renderer.setRefractionEnabled(refractionEnabled);
    renderer.execute(inoutImageRef, qualityRef, sceneSnapshotRef, reportRef, outDepthRef, depthMode, 0, 0,
        inoutImageRef->getXSize(), inoutImageRef->getYSize());
    rayStatistics = renderer.getRayStatistics();
    marchingStatistics = renderer.getMarchingStatistics();
}
