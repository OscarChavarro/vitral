#include <cstdio>
#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "Main.h"
#include "options/CrtSimulatorOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/gui/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

static const int EXIT_CODE_VULKAN_ERROR = 1;
static const int DEFAULT_WIDTH = 1024;
static const int DEFAULT_HEIGHT = 768;
/** Real seconds between window title updates */
static const double TITLE_PERIOD = 0.25;

Main::Main() : cameraController(nullptr), window(nullptr)
{
}

void
Main::onGlfwError(int error, const char *description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void
Main::configureCamera()
{
    // As vitral's WireframeSwingExample, a bit farther away
    const double degToRad = java::Math::PI / 180.0;
    camera.setPosition(Vector3Dd(8.6, -5.4, 5.4));
    camera.setRotation(Matrix4x4d().eulerAnglesRotation(
        148.0 * degToRad, -25.0 * degToRad, 0.0));
    camera.setNearPlaneDistance(0.5);
    camera.setFarPlaneDistance(100.0);
}

bool
Main::initContext()
{
    VulkanContextCreateInfo info;
    uint32_t count = 0;
    const char **extensions = glfwGetRequiredInstanceExtensions(&count);
    for (uint32_t i = 0; i < count; i++) {
        info.addInstanceExtension(extensions[i]);
    }
    info.addDeviceExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    info.addInstanceLayer("VK_LAYER_LUNARG_monitor", true);
    portabilitySubset.requestOptional(info);
    if (!context.initInstance(info)) {
        return false;
    }
    java::ArrayList<uint32_t> devices;
    context.getCompatibleDevices(info, devices);
    if (devices.size() == 0) {
        fprintf(stderr, "No Vulkan 1.4 device with graphics, compute and "
                        "presentation support\n");
        return false;
    }
    const java::String deviceName = context.getPhysicalDeviceName(devices.get(0));
    printf("Device: %s\n", deviceName.c_str());
    if (!context.initDevice(devices.get(0), info)) {
        fprintf(stderr, "Vulkan device creation failed on %s\n", deviceName.c_str());
        return false;
    }
    portabilitySubset.printUnsupportedFeatures(context);

    java::ArrayList<java::String> searchPaths;
    searchPaths.add(".");
    renderer.init(context.vkDevice, context.vkPhysicalDevice,
        context.contextQueueGraphicsComputeTransfer.queue,
        context.contextQueueGraphicsComputeTransfer.familyIndex, searchPaths);
    return true;
}

int
Main::interactiveExecution(const CrtSimulatorOptions &options,
    const WindowSystemOptions &windowOptions)
{
    glfwSetErrorCallback(&Main::onGlfwError);
    GlfwSystem::prepareInitialization(windowOptions);
    if (!glfwInit()) {
        return EXIT_CODE_VULKAN_ERROR;
    }
    if (!glfwVulkanSupported()) {
        fprintf(stderr, "GLFW: Vulkan not supported\n");
        glfwTerminate();
        return EXIT_CODE_VULKAN_ERROR;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = GlfwSystem::createWindow(windowOptions);
    if (window == nullptr || !initContext()) {
        glfwTerminate();
        return EXIT_CODE_VULKAN_ERROR;
    }
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if (glfwCreateWindowSurface(context.vkInstance, window, nullptr, &surface) !=
        VK_SUCCESS) {
        fprintf(stderr, "Failed to create a window surface\n");
        context.deinit();
        glfwTerminate();
        return EXIT_CODE_VULKAN_ERROR;
    }

    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    int exitCode = 0;
    if (!renderer.attachSurface(surface, static_cast<uint32_t>(width),
            static_cast<uint32_t>(height), options.useVsync())) {
        exitCode = EXIT_CODE_VULKAN_ERROR;
    }
    else {
        cameraController = new CameraControllerAquynza(&camera);
        windowInteraction.attach(window, &simulation, &renderer, cameraController);
        simulation.printUsage();
        double previous = glfwGetTime();
        double titleTime = 0.0;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            glfwGetFramebufferSize(window, &width, &height);
            if (width == 0 || height == 0) {
                glfwWaitEventsTimeout(0.05);
                previous = glfwGetTime();
                continue;
            }
            if (renderer.takeResizedFlag()) {
                const VkExtent2D extent = renderer.getExtent();
                simulation.onTubeResized(extent.width, extent.height);
            }
            const double now = glfwGetTime();
            const double elapsed = now - previous;
            previous = now;
            simulation.update(elapsed, windowInteraction.takeCameraChanged(), frame);
            renderer.drawFrame(frame);

            titleTime += elapsed;
            if (titleTime >= TITLE_PERIOD) {
                titleTime = 0.0;
                char title[256];
                simulation.describe(title, sizeof(title));
                glfwSetWindowTitle(window, title);
            }
        }
    }

    renderer.destroy();
    vkDestroySurfaceKHR(context.vkInstance, surface, nullptr);
    context.deinit();
    delete cameraController;
    cameraController = nullptr;
    glfwDestroyWindow(window);
    window = nullptr;
    glfwTerminate();
    return exitCode;
}

int
Main::run(int argc, char **argv)
{
    CrtSimulatorOptions options;
    WindowSystemOptions windowOptions(DEFAULT_WIDTH, DEFAULT_HEIGHT, "CRT simulator", false);
    CommandLineParser parser("CrtSimulator", "[options]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }
    options.applyTo(simulation.getSettings());
    configureCamera();
    printf("Building the scene (PolyhedralBoundedSolid only)...\n");
    scene.createDefaultScene();
    printf("Scene: %ld solids\n", scene.getBodies().size());
    simulation.init(&scene, &camera);
    return interactiveExecution(options, windowOptions);
}

int
main(int argc, char **argv)
{
    Main application;
    return application.run(argc, argv);
}
