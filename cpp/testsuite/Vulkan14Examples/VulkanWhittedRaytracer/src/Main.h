#ifndef __MAIN__
#define __MAIN__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "gui/WindowInteraction.h"
#include "model/RaytracingMethod.h"
#include "render/orchestration/VulkanRenderer.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanPortabilitySubset.h"

struct GLFWwindow;
class VulkanWhittedRaytracerOptions;
class CameraController;
class WindowSystemOptions;

/**
Vulkan Whitted ray tracer over OBJ scenes. `--offline` renders one frame
without a window and saves it (the GPU counterpart of vitral's
RaytracingOfflineExample); otherwise a GLFW window shows the traced image
and the vitral camera controller moves the camera.

`--method` selects the GPU backend (see `RaytracingMethod`); with `auto`,
`initContext` takes the hardware ray tracing backend when some device has
the extensions, and the compute backend otherwise. Devices are ranked
discrete > integrated > virtual > CPU, and a CPU device with ray tracing
(lavapipe) does not win over a GPU that can run the compute backend.
*/
class Main {
  public:
    Main();
    int run(int argc, char **argv);

  private:
    static const int IMAGE_WIDTH = 1280;
    static const int IMAGE_HEIGHT = 720;

    static void onGlfwError(int error, const char *description);

    void configureCamera();
    bool initContext(bool withWindow);
    void addCommonRequirements(VulkanContextCreateInfo &info, bool withWindow);
    bool selectDevice(VulkanContextCreateInfo &rtxInfo,
        VulkanContextCreateInfo &computeInfo, uint32_t &outDeviceIndex,
        RaytracingMethod::Value &outMethod);
    void loadScene();
    int renderSceneFiles(const VulkanWhittedRaytracerOptions &options);
    int offlineExecution(const java::String &outputFile, int timingFrames);
    int interactiveExecution(const java::String &outputFile,
        const WindowSystemOptions &windowOptions);
    bool saveImage(RGBImageUncompressed *image, const java::String &outputFile);

    RaytracingMethod::Value requestedMethod;
    VulkanContext context;
    VulkanPortabilitySubset portabilitySubset;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures;
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingPipelineFeatures;
    VulkanRenderer renderer;
    Camera camera;
    CameraController *cameraController;
    WindowInteraction windowInteraction;
    GLFWwindow *window;
};

#endif
