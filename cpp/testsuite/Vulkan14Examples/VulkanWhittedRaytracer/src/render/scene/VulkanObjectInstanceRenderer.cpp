#include "java/util/ArrayList.txx"

#include "render/scene/VulkanObjectInstanceRenderer.h"

VulkanTlasInstance
VulkanObjectInstanceRenderer::toTlasInstance(const ObjectInstance &instance)
{
    VulkanTlasInstance tlasInstance;
    tlasInstance.transform = instance.transform;
    // One BLAS per loaded model, and the shaders read the model's ObjDesc
    // through gl_InstanceCustomIndexEXT: both are the model index.
    tlasInstance.blasId = instance.objIndex;
    tlasInstance.customIndex = instance.objIndex;
    tlasInstance.mask = 0xFF;
    tlasInstance.sbtRecordOffset = instance.sbtRecordOffset;
    tlasInstance.flags =
        VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
    return tlasInstance;
}

void
VulkanObjectInstanceRenderer::toTlasInstances(
    const Scene &scene, java::ArrayList<VulkanTlasInstance> &outInstances)
{
    outInstances.clear();
    outInstances.ensureCapacity(scene.instances.size());
    for (long int i = 0; i < scene.instances.size(); i++) {
        outInstances.add(toTlasInstance(scene.instances.get(i)));
    }
}
