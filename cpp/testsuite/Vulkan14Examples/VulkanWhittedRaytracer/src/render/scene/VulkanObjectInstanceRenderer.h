#ifndef __VULKAN_OBJECT_INSTANCE_RENDERER__
#define __VULKAN_OBJECT_INSTANCE_RENDERER__

#include "java/util/ArrayList.h"
#include "model/ObjectInstance.h"
#include "model/Scene.h"
#include "vsdk/toolkit/render/vulkan14/topLevelAccelerationStructure/VulkanTlasInstance.h"

/**
Maps the application scene model to the library's TLAS instances. This is the
only place that knows how `ObjectInstance` indices relate to BLAS, object
descriptors and hit groups.
*/
class VulkanObjectInstanceRenderer {
  public:
    static VulkanTlasInstance toTlasInstance(const ObjectInstance &instance);
    static void toTlasInstances(
        const Scene &scene, java::ArrayList<VulkanTlasInstance> &outInstances);
};

#endif
