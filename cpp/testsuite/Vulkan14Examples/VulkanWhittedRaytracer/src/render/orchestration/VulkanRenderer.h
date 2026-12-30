#ifndef __VULKAN_RENDERER__
#define __VULKAN_RENDERER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "animation/AnimationController.h"
#include "io/SceneLoader.h"
#include "model/PushConstantRaster.h"
#include "model/RaytracingMethod.h"
#include "model/RaytracingSettings.h"
#include "model/Scene.h"
#include "render/orchestration/VulkanComputeRaytracingRenderer.h"
#include "render/orchestration/VulkanParametricRaytracingRenderer.h"
#include "render/orchestration/VulkanRaytracingRenderer.h"
#include "render/scene/VulkanComputeSceneRenderer.h"
#include "render/scene/VulkanParametricSceneRenderer.h"
#include "render/scene/VulkanSceneRenderer.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Df.h"
#include "vsdk/toolkit/render/vulkan14/image/VulkanOffscreenRenderTarget.h"
#include "vsdk/toolkit/render/vulkan14/memory/VulkanResourceAllocatorDma.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanFullscreenPass.h"
#include "vsdk/toolkit/render/vulkan14/shader/VulkanSpirvReader.h"
#include "vsdk/toolkit/render/vulkan14/swapChain/VulkanSwapChainFrames.h"

class Camera;
class RGBImageUncompressed;

/**
Frame orchestration of the Whitted ray tracer. The scene (OBJ models and
instances) is traced into an offscreen RGBA32F image; offline, that image is
read back to the host, and with a window it is drawn to the swap chain by a
fullscreen tone mapping pass (`post.frag`).

The tracing itself is done by one of two backends (`RaytracingMethod`):
`rtx` (`VulkanSceneRenderer` + `VulkanRaytracingRenderer`, hardware
acceleration structures) or `gpu-compute` (`VulkanComputeSceneRenderer` +
`VulkanComputeRaytracingRenderer`, software BVH in a compute shader). Both
write the same offscreen image, so presentation and export do not change.

Independently of the backend, `RaytracingSettings::parametricGeometry`
selects the parametric mode (`p` key): the instances that have a
parametric geometry (`addParametricGeometry`: a vitral `Sphere` or
`InfinitePlane`) are traced with explicit ray-surface intersections in compute shaders
(`VulkanParametricSceneRenderer` + `VulkanParametricRaytracingRenderer`),
and their meshes, the BVH and the instances without one are not used.
*/
class VulkanRenderer {
  public:
    VulkanRenderer();

    /**
    @param method `RTX` or `GPU_COMPUTE` (already resolved, not `AUTO`); the
    device must have been created with the extensions of that backend
    */
    void init(RaytracingMethod::Value method, VkDevice device,
        VkPhysicalDevice physicalDevice, VkQueue queue, uint32_t queueFamilyIndex,
        const java::ArrayList<java::String> &searchPaths);
    void setCamera(Camera *camera);
    /**
    Counts the traversal work of every traced frame (gpu-compute only: the
    hardware path has no counters); call it before `prepare`.
    */
    void setTraversalCountersEnabled(bool enabled);
    /** Counters of the last traced frame, or a note when not available */
    void printTraversalCounters();
    void loadModel(const java::String &fileName,
        const Matrix4x4f &transform = Matrix4x4f(), uint32_t sbtRecordOffset = 0);
    /**
    Parametric mode replacement of the mesh of instance `instanceIndex`
    (in `loadModel` order): a vitral `Sphere` or `InfinitePlane` in the
    object space of the instance, placed by its transform; the renderer
    takes ownership. Call it after the `loadModel` of the instance and
    before `prepare`.
    */
    void addParametricGeometry(uint32_t instanceIndex, Geometry *geometry);
    /** Parametric mode tile side, see
    `VulkanParametricRaytracingRenderer::setTileSize`; before `prepare` */
    void setParametricTileSize(uint32_t tileSize);
    /**
    Creates the device resources that depend on the whole scene (descriptor
    sets, acceleration structures, ray tracing pipeline) and the offscreen
    image; call it after the last `loadModel`.
    */
    bool prepare(const VkExtent2D &size);
    /** Swap chain and presentation pass, for interactive use */
    bool attachSurface(VkSurfaceKHR surface, uint32_t width, uint32_t height);
    void resize(uint32_t width, uint32_t height);
    /** Traces and presents one frame on the attached surface */
    void drawFrame();
    /**
    Traces one frame into the offscreen image and reads it back.
    @return a new image owned by the caller, or null on failure
    */
    RGBImageUncompressed *renderToImage();
    /**
    Image last traced by `drawFrame` (or `renderToImage`).
    @return a new image owned by the caller, or null on failure
    */
    RGBImageUncompressed *readOffscreenImage();
    /**
    Traces `frames` frames into the offscreen image, after one warm-up
    frame, and prints the GPU time of the trace (timestamp queries around
    `cmdTrace`): minimum, average and maximum, in milliseconds.
    @return false when the queue has no timestamps
    */
    bool benchmarkTrace(int frames);

    void configureSphereOrbit(uint32_t centerInstanceIndex,
        uint32_t orbitingInstanceIndex, float orbitRadius,
        float orbitPeriodSeconds);
    void updateAnimation();
    void destroy();

    RaytracingSettings &getSettings();
    AnimationController &getAnimationController();
    VkExtent2D getExtent() const;
    RaytracingMethod::Value getMethod() const;

  private:
    void cmdTrace(VkCommandBuffer cmd);
    void cmdTraceParametric(VkCommandBuffer cmd, const GlobalUniforms &camera);
    bool isParametric() const;
    void setOutputImage(VkImageView outputImageView);
    /** Pipeline stage that writes the offscreen image */
    VkPipelineStageFlags2 getTraceStage() const;
    void updateCameraViewport();

    RaytracingMethod::Value method;
    VkDevice vkDevice;
    VkPhysicalDevice vkPhysicalDevice;
    VkQueue vkQueue;
    uint32_t queueFamilyIndex;

    VulkanResourceAllocatorDma resourceAllocator;
    VulkanSpirvReader spirvReader;
    SceneLoader sceneLoader;
    Scene scene;
    VulkanSceneRenderer sceneRenderer;
    VulkanRaytracingRenderer raytracingRenderer;
    VulkanComputeSceneRenderer computeSceneRenderer;
    VulkanComputeRaytracingRenderer computeRaytracingRenderer;
    VulkanParametricSceneRenderer parametricSceneRenderer;
    VulkanParametricRaytracingRenderer parametricRaytracingRenderer;
    VulkanOffscreenRenderTarget offscreen;
    VulkanSwapChainFrames frames;
    VulkanFullscreenPass presentationPass;
    bool surfaceAttached;
    bool traversalCountersEnabled;

    Camera *camera;
    PushConstantRaster light;
    Vector4Df clearColor;
    RaytracingSettings settings;
    AnimationController animationController;
    uint32_t centerInstanceIndex;
    uint32_t orbitingInstanceIndex;
};

#endif
