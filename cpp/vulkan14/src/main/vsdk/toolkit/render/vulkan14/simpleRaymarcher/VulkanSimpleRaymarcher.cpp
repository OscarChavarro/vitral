#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaymarcher/VulkanSimpleRaymarcher.h"

VulkanSimpleRaymarcher::VulkanSimpleRaymarcher(VulkanSession &session)
    : VulkanSimpleRaytracer(session), stepSize(RaymarchingIntersector::DEFAULT_STEP_SIZE),
      hasVoxels(false), deviceHasRayQueries(session.isRayQueryEnabled()), voxelStructure(session)
{
}

const RaymarchingConfiguration &
VulkanSimpleRaymarcher::getConfiguration() const
{
    return configuration;
}

void
VulkanSimpleRaymarcher::setConfiguration(const RaymarchingConfiguration &newConfiguration)
{
    configuration = newConfiguration;
}

bool
VulkanSimpleRaymarcher::isHardwareUsed() const
{
    return false;
}

void
VulkanSimpleRaymarcher::prepareBodies(SimpleSceneSnapshot &snapshot)
{
    SimpleRaymarcher::prepareSignedDistances(snapshot.getSimpleBodies(), configuration);
}

bool
VulkanSimpleRaymarcher::prepareGeometry(
    SimpleSceneSnapshot &snapshot, const RendererConfiguration &, VulkanPreparedScene &outScene)
{
    outScene.setSignedDistances(true);
    outScene.build(*snapshot.getPreparedScene());
    hasVoxels = VulkanVoxelAccelerationStructure::hasVoxels(outScene);
    stepSize = RaymarchingIntersector(*snapshot.getPreparedScene(), configuration).getStepSize();
    return true;
}

java::String
VulkanSimpleRaymarcher::getComputeStage() const
{
    return "simpleRaymarcher.comp";
}

uint32_t
VulkanSimpleRaymarcher::getComputeVariant() const
{
    return static_cast<uint32_t>(configuration.getMethod());
}

bool
VulkanSimpleRaymarcher::isRayQueryUsed() const
{
    return configuration.getMethod() == RaymarchingMethod::ANALYTIC_VOXELS && hasVoxels && deviceHasRayQueries &&
        isHardwareRayTracingWanted();
}

bool
VulkanSimpleRaymarcher::buildRayQueryStructure(const VulkanGeometryTables &tables)
{
    return voxelStructure.build(tables);
}

VkAccelerationStructureKHR
VulkanSimpleRaymarcher::getRayQueryStructure() const
{
    return voxelStructure.getHandle();
}

/** In the order of `raymarching.glsl` */
void
VulkanSimpleRaymarcher::addFrameNumbers(
    const CameraSnapshot &camera, java::ArrayList<double> &inoutNumbers)
{
    const RaymarchingConfiguration marching = SimpleRaymarcher::forCamera(configuration, camera);
    const Vector3Dd eye = camera.getEyePosition();
    inoutNumbers.add(eye.x());
    inoutNumbers.add(eye.y());
    inoutNumbers.add(eye.z());
    inoutNumbers.add(stepSize);
    inoutNumbers.add(marching.getClarityProportion());
    inoutNumbers.add(marching.getClarityExponent());
    inoutNumbers.add(marching.getPrecision());
    inoutNumbers.add(marching.getMaximumDistance());
    inoutNumbers.add(marching.getMaximumSteps());
    inoutNumbers.add(marching.usesConvexity() ? 1.0 : 0.0);
    inoutNumbers.add(marching.getRelaxation());
    inoutNumbers.add(marching.getPlanarRelaxation());
    inoutNumbers.add(marching.getAmplification());
}
