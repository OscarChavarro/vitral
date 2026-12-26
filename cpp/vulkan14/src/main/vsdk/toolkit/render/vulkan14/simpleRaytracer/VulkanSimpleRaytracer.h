#ifndef __VULKAN_SIMPLE_RAYTRACER__
#define __VULKAN_SIMPLE_RAYTRACER__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include <vulkan/vulkan_core.h>

#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingPipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPreparedScene.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanTableBuffers.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanReadbackBuffer.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanRowRecorder.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanShadingTables.h"

class CameraSnapshot;
class RGBImageUncompressed;
class RendererConfiguration;
class SimpleSceneSnapshot;
class VulkanSession;
class ZBuffer;

/**
`SimpleRaytracer` on the device: the same illumination model over the same
geometry, for any scene whose geometries have a GLSL module (see
`VulkanGeometryPackers`).

The scene is prepared and copied in `setScene`; `execute` only traces, so a
sequence of images with different cameras pays it once.
*/
class VulkanSimpleRaytracer : private VulkanRowRecorder {
  private:
    static const uint32_t PUSH_CONSTANT_SIZE = 6 * sizeof(int32_t);

    VulkanSession &session;
    bool doublePrecision;
    bool hardwareRayTracing;
    VulkanPreparedScene preparedScene;
    VulkanShadingTables shadingTables;
    VulkanSceneBuffers sceneBuffers;
    VulkanTableBuffers shadingBuffers;
    VulkanBufferResource frameBuffer;
    VulkanReadbackBuffer outputBuffer;
    VulkanReadbackBuffer distanceBuffer;
    int outputWidth;
    int outputHeight;
    /** Of the image that is being computed */
    java::ArrayList<VkDescriptorBufferInfo> boundBuffers;
    VulkanComputePipeline pipeline;
    VulkanSceneAccelerationStructure accelerationStructure;
    VulkanRayTracingPipeline rayTracingPipeline;
    // What the current pipeline was made for: it serves other scenes alike
    bool pipelineCreated;
    bool pipelineWithHardware;
    bool pipelineWithDoubles;
    int pipelineCsgBodies;
    uint32_t pipelineGeometryTypes;
    bool ready;
    double preparationTime;
    double uploadTime;
    double traceTime;

    bool isHardwareUsed() const;
    bool ensurePipeline();
    bool createPipeline();
    template <class T>
    void configurePipeline(T &target, VkShaderStageFlags stages);
    void writeCamera(const CameraSnapshot &camera);
    void bindBuffers();
    void cmdComputeRows(VkCommandBuffer cmd, int firstRow, int rowCount) override;
    VkPipelineStageFlags2 getShaderStage() const override;
    bool readImage(RGBImageUncompressed &outImage);
    bool readDepth(
        const CameraSnapshot &camera, DepthBufferMode depthMode, ZBuffer &outDepth);
    void destroyBuffer(VulkanBufferResource &buffer);

  public:
    /** @param inSession initialized; it must outlive this object */
    explicit VulkanSimpleRaytracer(VulkanSession &inSession);
    ~VulkanSimpleRaytracer() override;

    /**
    Arithmetic of the shaders: single precision, or the much slower double one
    that separates the errors of precision from the other ones. Before
    `setScene`.
    */
    void setDoublePrecision(bool value);

    /**
    Who finds the hits: the ray tracing hardware, when the session has it
    enabled, or the compute shaders (the default). The double precision
    variant is always computed. Before `setScene`.
    */
    void setHardwareRayTracing(bool value);

    /**
    Prepares and copies a scene. The snapshot is not used afterwards.
    @return false when the scene cannot be rendered (see
    `getUnsupportedFeatures`); nothing is rendered in part
    */
    bool setScene(SimpleSceneSnapshot &snapshot, const RendererConfiguration &configuration);
    /** What the last scene has that the device cannot render, a line each */
    java::ArrayList<java::String> getUnsupportedFeatures() const;

    /**
    Renders the scene of `setScene`.
    @param outImage image of the size of the viewport of the camera
    @return false without a scene, or when the device fails
    */
    bool execute(const CameraSnapshot &camera, RGBImageUncompressed &outImage);

    /**
    As `execute`, with the depth buffer that `ParallelRaytracer` gives.
    @param outDepth of the size of the image; not used for `NONE`
    */
    bool execute(const CameraSnapshot &camera, RGBImageUncompressed &outImage,
        DepthBufferMode depthMode, ZBuffer *outDepth);

    /** Seconds of the last `setScene` in the CPU */
    double getPreparationTime() const;
    /** Seconds of the last `setScene` in copies and in the compiler of the
    device */
    double getUploadTime() const;
    /** Seconds of the last `execute`, with the copy of the image */
    double getTraceTime() const;
    /** Bytes of the tables of the geometry */
    VkDeviceSize getSceneSizeInBytes() const;
};

#endif
