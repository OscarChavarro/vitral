#ifndef __MAIN__
#define __MAIN__

#include "gui/WindowInteraction.h"
#include "model/PolyhedralScene.h"
#include "simulation/CrtSimulation.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/crt/CrtFrame.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanPortabilitySubset.h"
#include "vsdk/toolkit/render/vulkan14/crt/VulkanCrtRenderer.h"

struct GLFWwindow;
class CameraController;
class CrtSimulatorOptions;
class WindowSystemOptions;

/**
Calligraphic CRT simulator: a scene of `PolyhedralBoundedSolid` bodies,
built in memory, drawn with Appel's hidden line algorithm as a display file
(`Calligraphic2DBuffer` lines with beam timestamps) and shown on the
simulated vector display of Vitral (`CrtDisplay`, `VulkanCrtRenderer`): beam
spot, phosphor decay, refresh or storage, burn-in and face plate optics. The
vitral camera
controller moves the camera, as in vitral's WireframeSwingExample.

Only core Vulkan 1.4 (dynamic rendering, push descriptors) and the swap
chain extension are needed: no ray tracing, no mesh shaders.
*/
class Main {
  public:
    Main();
    int run(int argc, char **argv);

  private:
    static void onGlfwError(int error, const char *description);

    void configureCamera();
    bool initContext();
    int interactiveExecution(const CrtSimulatorOptions &options,
        const WindowSystemOptions &windowOptions);
    /** Without a window and with a fixed clock: equal runs give equal images */
    int captureExecution(const CrtSimulatorOptions &options,
        const WindowSystemOptions &windowOptions);

    VulkanContext context;
    VulkanPortabilitySubset portabilitySubset;
    PolyhedralScene scene;
    Camera camera;
    CameraController *cameraController;
    CrtSimulation simulation;
    VulkanCrtRenderer renderer;
    CrtFrame frame;
    WindowInteraction windowInteraction;
    GLFWwindow *window;
};

#endif
