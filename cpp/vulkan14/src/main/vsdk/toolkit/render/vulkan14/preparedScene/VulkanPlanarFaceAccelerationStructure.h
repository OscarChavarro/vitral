#ifndef __VULKAN_PLANAR_FACE_ACCELERATION_STRUCTURE__
#define __VULKAN_PLANAR_FACE_ACCELERATION_STRUCTURE__

#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRaytracingBuilderKhr.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

/**
The faces of a `PlanarFaceTable` in the acceleration structure of the ray
tracing hardware, for the ray queries of `geometry/planarFaceRayQueries.glsl`:
one box for each face, whose primitive index is the face in the table, in one
instance. The hardware only
finds the boxes along a ray; the shader tests the face in them with the same
code as the compute shaders, in the precision of the shaders.
*/
class VulkanPlanarFaceAccelerationStructure final {
  private:
    /**
    Growth of a box relative to the size of the scene: the hardware walks a
    single precision copy of the ray, which may pass a little away from the
    ray of the shader
    */
    static const double BOX_MARGIN;

    VulkanRaytracingBuilderKhr builder;
    VulkanBufferResource boxBuffer;
    bool built;

  public:
    VulkanPlanarFaceAccelerationStructure();
    ~VulkanPlanarFaceAccelerationStructure();
    VulkanPlanarFaceAccelerationStructure(const VulkanPlanarFaceAccelerationStructure &) = delete;
    VulkanPlanarFaceAccelerationStructure &operator=(const VulkanPlanarFaceAccelerationStructure &) = delete;

    /**
    @param session with ray tracing; it must outlive the structure (or
    `destroy` be called before)
    @param faceBounds minimum x, y, z and maximum x, y, z of each face
    */
    void build(VulkanSession &session, const java::ArrayList<double> &faceBounds);
    void destroy(VulkanSession &session);
    /**
    @return the bytes of the device that `build` takes while it runs: the
    boxes, the structures and the scratch memory of their construction
    */
    static VkDeviceSize getRequiredBytes(VulkanSession &session, long int numberOfFaces);
    VkAccelerationStructureKHR getHandle() const;
};

#endif
