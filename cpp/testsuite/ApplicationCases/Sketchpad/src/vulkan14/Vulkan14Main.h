#ifndef __VULKAN_14_MAIN__
#define __VULKAN_14_MAIN__

#include "vsdk/toolkit/render/vulkan14/context/VulkanContext.h"
#include "vsdk/toolkit/render/vulkan14/context/VulkanPortabilitySubset.h"

struct GLFWwindow;
class ScopeWindow;
class SketchpadApplication;
class Vulkan14Options;
class WindowSystemOptions;

/**
Sketchpad in its own window, on a simulated CRT drawn with Vulkan 1.4.
*/
class Vulkan14Main {
  private:
    VulkanContext context;
    VulkanPortabilitySubset portabilitySubset;

    static void onGlfwError(int error, const char *descriptionRef);
    bool initContext(ScopeWindow &scope);
    int runWindow(SketchpadApplication &application, ScopeWindow &scope, const Vulkan14Options &options,
        const WindowSystemOptions &windowOptions);
    static int runCapture(SketchpadApplication &application, ScopeWindow &scope, const Vulkan14Options &options,
        const WindowSystemOptions &windowOptions);

  public:
    int run(int argc, char **argv);
};

#endif
