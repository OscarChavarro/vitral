#ifndef __VULKAN_PARAMETRIC_RAYTRACING_RENDERER__
#define __VULKAN_PARAMETRIC_RAYTRACING_RENDERER__

#include "model/GlobalUniforms.h"
#include "model/PushConstantParametric.h"
#include "model/PushConstantRaster.h"
#include "model/RaytracingSettings.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include "vsdk/toolkit/render/vulkan14/descriptorSets/VulkanDescriptorSetBindings.h"
#include "vsdk/toolkit/render/vulkan14/resource/VulkanBufferResource.h"

class VulkanParametricSceneRenderer;
class VulkanResourceAllocator;
class VulkanSpirvReader;

/**
Whitted ray tracing of the parametric mode: explicit ray-surface
intersections instead of meshes and a BVH, only with compute shaders
(`etc/vulkanShaders/computeShaders/parametric`), so it runs with any
backend. A wavefront tracer: the rays, closest hits and path states of
every pixel live in storage buffers of packed records (the radiance
gathers in the output image), and each frame is

    parametricRayGeneration                  (every pixel)
    for each bounce:
        parametricIntersect                  (active paths, closest hit)
        parametricShade                      (active paths, writes the image,
                                              fills the shadow and next queues)
        parametricQueueDispatch              (size them)
        parametricIntersect                  (shadow queue, any hit)
        parametricShadowResolve              (shadow queue, adds the light)

with a memory barrier between dispatches. After the ray generation, the
dispatches go through work queues (`Queue`) with vkCmdDispatchIndirect, so
each bounce costs in proportion to the paths still alive (only the glass
refractions after the first one). Each primitive type has its own GLSL
module (`sphere.glsl`, `infinitePlane.glsl`: the counterparts of the vitral
`Sphere` and `InfinitePlane`) and buffer (`VulkanParametricSceneRenderer`),
linked into the single intersection shader so a ray is read once per pass; all the pipelines share one
layout: the push descriptor set of `ParametricBindings` and
`PushConstantParametric`.
*/
class VulkanParametricRaytracingRenderer {
  public:
    /** Same secondary ray depth as the mesh backends */
    static const int MAX_SUPPORTED_BOUNCES = 15;
    static const uint32_t WORKGROUP_SIZE = 64;

    VulkanParametricRaytracingRenderer();

    void init(VkDevice device, VkPhysicalDevice physicalDevice,
        VulkanResourceAllocator *allocator);
    /**
    Side of the square tiles the image is traced in, one tile after another
    (0: the whole image at once); call it before `createPipelines`.
    */
    void setTileSize(uint32_t tileSize);
    /**
    @param outputImageView storage image (VK_IMAGE_LAYOUT_GENERAL)
    @param size output image size: sizes the ray, hit, path and queue
    buffers
    */
    bool createPipelines(const VulkanSpirvReader &spirvReader,
        VkImageView outputImageView, const VkExtent2D &size);
    /** Image written from the next `cmdRaytrace` on, and its size (after
    a resize: the device must be idle) */
    void setOutputImage(VkImageView outputImageView, const VkExtent2D &size);
    void cmdRaytrace(VkCommandBuffer cmd, const VulkanParametricSceneRenderer &scene,
        const Vector4Df &clearColor, const PushConstantRaster &light,
        const GlobalUniforms &camera, const RaytracingSettings &settings);
    void destroy();

  private:
    enum Stage {
        RAY_GENERATION,
        INTERSECT,
        SHADE,
        SHADOW_RESOLVE,
        QUEUE_DISPATCH,
        STAGE_COUNT
    };
    /** Work queues, `PARAMETRIC_QUEUE_*` of `parametricCommon.glsl` */
    enum Queue {
        ACTIVE_QUEUE_0 = 0,
        ACTIVE_QUEUE_1 = 1,
        SHADOW_QUEUE_0 = 2,
        SHADOW_QUEUE_1 = 3,
        QUEUE_COUNT = 4
    };
    static const char *SHADER_FILES[STAGE_COUNT];

    bool checkLimits();
    void createDescriptorSetLayout();
    void createRayBuffers(const VkExtent2D &size);
    void destroyRayBuffers();
    /** One invocation per pixel of the tile, `RAY_GENERATION` */
    void cmdDispatchPixels(VkCommandBuffer cmd, Stage stage,
        PushConstantParametric &pushConstant, uint32_t pixels);
    /** Every stage over one tile */
    void cmdTraceTile(VkCommandBuffer cmd, PushConstantParametric &pushConstant,
        uint32_t x, uint32_t y, uint32_t width, uint32_t height);
    /** One invocation per entry of `queue` (vkCmdDispatchIndirect) */
    void cmdDispatchQueue(VkCommandBuffer cmd, Stage stage,
        PushConstantParametric &pushConstant, Queue queue, uint32_t firstRay,
        bool anyHit);
    /** Dispatch arguments of the queues of `sizeMask` from their counts,
    then empties the queues of `resetMask` (bit per queue) */
    void cmdSizeQueues(VkCommandBuffer cmd, PushConstantParametric &pushConstant,
        uint32_t sizeMask, uint32_t resetMask);
    /** First queue: every pixel, set by the host */
    void cmdResetQueues(VkCommandBuffer cmd, uint32_t pixels);
    static void cmdComputeBarrier(VkCommandBuffer cmd);
    void computeGroups(uint32_t invocations, uint32_t &outX, uint32_t &outY) const;

    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VulkanResourceAllocator *resourceAllocator;
    uint32_t maxWorkGroupCountX;
    VulkanDescriptorSetBindings bindings;
    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;
    VkPipeline pipelines[STAGE_COUNT];
    VkImageView outputImageView;
    VkExtent2D extent;
    uint32_t tileSize;
    /** Buffers hold the records of one tile of this size */
    VkExtent2D tileExtent;
    /** Two rays per pixel (primary, shadow), with their hits; one path
    attenuation */
    VulkanBufferResource rayBuffer;
    VulkanBufferResource hitBuffer;
    VulkanBufferResource pathBuffer;
    /** Light of each lit point waiting for its shadow ray */
    VulkanBufferResource pendingLightBuffer;
    /** QUEUE_COUNT lists of pixel indices; their counts and dispatch
    arguments */
    VulkanBufferResource queueBuffer;
    VulkanBufferResource queueCounterBuffer;
    bool rayBuffersCreated;
};

#endif
