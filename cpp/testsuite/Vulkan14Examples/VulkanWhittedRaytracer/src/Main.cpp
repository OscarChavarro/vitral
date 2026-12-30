#include <cstdio>
#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "Main.h"
#include "gui/KeyboardInteraction.h"
#include "io/ImageExporter.h"
#include "mitScene/MitSceneRenderer.h"
#include "options/VulkanWhittedRaytracerOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4f.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/gui/camera/CameraControllerAquynza.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/vulkan14/rayTracing/VulkanRayTracingExtensions.h"

static const int EXIT_CODE_VULKAN_ERROR = 1;
static const int EXIT_CODE_IMAGE_ERROR = 3;

Main::Main()
    : requestedMethod(RaytracingMethod::AUTO), cameraController(nullptr),
      window(nullptr)
{
    accelerationStructureFeatures = VkPhysicalDeviceAccelerationStructureFeaturesKHR{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    rayTracingPipelineFeatures = VkPhysicalDeviceRayTracingPipelineFeaturesKHR{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
}

void
Main::onGlfwError(int error, const char *description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

void
Main::configureCamera()
{
    const double degToRad = java::Math::PI / 180.0;
    const Matrix4x4d zRotation = Matrix4x4d().identity().axisRotation(
        90.0 * degToRad, Vector3Dd(0.0, 0.0, 1.0));
    const Matrix4x4d xRotation = Matrix4x4d().identity().axisRotation(
        -45.0 * degToRad, Vector3Dd(1.0, 0.0, 0.0));
    camera.setRotation(xRotation.multiply(zRotation));
    camera.setPosition(Vector3Dd(0.0, -4.0, 4.0));
}

void
Main::addCommonRequirements(VulkanContextCreateInfo &info, bool withWindow)
{
    if (withWindow) {
        uint32_t count = 0;
        const char **extensions = glfwGetRequiredInstanceExtensions(&count);
        for (uint32_t i = 0; i < count; i++) {
            info.addInstanceExtension(extensions[i]);
        }
        info.addDeviceExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    }
    info.addInstanceLayer("VK_LAYER_LUNARG_monitor", true);
}

bool
Main::selectDevice(VulkanContextCreateInfo &rtxInfo,
    VulkanContextCreateInfo &computeInfo, uint32_t &outDeviceIndex,
    RaytracingMethod::Value &outMethod)
{
    // rtx: the three extensions, and not a portability implementation
    // (MoltenVK has no ray tracing; revisit if it gets it, see
    // doc/macPortability.md).
    java::ArrayList<uint32_t> rtxDevices;
    if (requestedMethod != RaytracingMethod::GPU_COMPUTE) {
        java::ArrayList<uint32_t> candidates;
        context.getCompatibleDevices(rtxInfo, candidates);
        for (long int i = 0; i < candidates.size(); i++) {
            if (!context.deviceHasExtension(
                    candidates.get(i), VulkanPortabilitySubset::EXTENSION_NAME)) {
                rtxDevices.add(candidates.get(i));
            }
        }
    }
    // gpu-compute: Vulkan 1.4, dynamic rendering and a graphics + compute
    // queue (checked by getCompatibleDevices / initDevice), whatever the
    // ray tracing support.
    java::ArrayList<uint32_t> computeDevices;
    if (requestedMethod != RaytracingMethod::RTX) {
        context.getCompatibleDevices(computeInfo, computeDevices);
    }

    // A software device (Mesa lavapipe advertises the ray tracing
    // extensions) only gets rtx when it was asked for explicitly or when no
    // hardware device can run gpu-compute.
    const bool rtxOnCpuOnly = rtxDevices.size() > 0 &&
        context.isCpuDevice(rtxDevices.get(0));
    const bool hardwareCompute = computeDevices.size() > 0 &&
        !context.isCpuDevice(computeDevices.get(0));
    if (rtxDevices.size() > 0 &&
        !(rtxOnCpuOnly && hardwareCompute &&
            requestedMethod != RaytracingMethod::RTX)) {
        outMethod = RaytracingMethod::RTX;
        outDeviceIndex = rtxDevices.get(0);
        return true;
    }
    if (requestedMethod == RaytracingMethod::RTX) {
        fprintf(stderr,
            "No Vulkan device with ray tracing support (%s, %s, %s); "
            "try --method gpu-compute\n",
            VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
            VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
            VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);
        return false;
    }
    if (computeDevices.size() > 0) {
        outMethod = RaytracingMethod::GPU_COMPUTE;
        outDeviceIndex = computeDevices.get(0);
        return true;
    }
    fprintf(stderr, "No Vulkan 1.4 device usable for ray tracing (neither "
                    "rtx nor gpu-compute)\n");
    return false;
}

bool
Main::initContext(bool withWindow)
{
    VulkanContextCreateInfo rtxInfo;
    addCommonRequirements(rtxInfo, withWindow);
    rtxInfo.addDeviceExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
        false, &accelerationStructureFeatures);
    rtxInfo.addDeviceExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
        false, &rayTracingPipelineFeatures);
    rtxInfo.addDeviceExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME);

    VulkanContextCreateInfo computeInfo;
    addCommonRequirements(computeInfo, withWindow);
    portabilitySubset.requestOptional(computeInfo);

    // Both create infos have the same instance layers and extensions.
    if (!context.initInstance(rtxInfo)) {
        return false;
    }
    uint32_t deviceIndex = 0;
    RaytracingMethod::Value method = RaytracingMethod::RTX;
    if (!selectDevice(rtxInfo, computeInfo, deviceIndex, method)) {
        return false;
    }
    const java::String deviceName = context.getPhysicalDeviceName(deviceIndex);
    printf("Ray tracing method: %s, device: %s\n", RaytracingMethod::name(method),
        deviceName.c_str());
    if (!context.initDevice(deviceIndex,
            method == RaytracingMethod::RTX ? rtxInfo : computeInfo)) {
        fprintf(stderr, "Vulkan device creation failed on %s\n",
            deviceName.c_str());
        return false;
    }
    // Only the rtx path enables the extensions; gpu-compute loads nothing
    VulkanRayTracingExtensions::load(context);
    portabilitySubset.printUnsupportedFeatures(context);

    java::ArrayList<java::String> searchPaths;
    searchPaths.add(".");
    searchPaths.add("../../..");
    renderer.init(method, context.vkDevice, context.vkPhysicalDevice,
        context.contextQueueGraphicsComputeTransfer.queue,
        context.contextQueueGraphicsComputeTransfer.familyIndex, searchPaths);
    renderer.setCamera(&camera);
    return true;
}

void
Main::loadScene()
{
    renderer.loadModel("../../../../etc/geometry/whittedScene/sphere.obj",
        Matrix4x4f().translation(0.0f, 0.0f, 1.0f));
    // Hit group 1: glass closest hit shader
    renderer.loadModel("../../../../etc/geometry/whittedScene/sphereGlass.obj",
        Matrix4x4f().translation(2.5f, 0.0f, 1.5f), 1);
    renderer.loadModel("../../../../etc/geometry/whittedScene/plane.obj", Matrix4x4f());
    renderer.configureSphereOrbit(0, 1, 2.5f, 8.0f);

    // Parametric mode (key P): the same instances as vitral geometries in
    // the object space of the loaded meshes: unit spheres (centered at the
    // origin, as every vitral Sphere), and the plane of plane.obj, whose +y
    // normal ReaderObj turns into +z (Y up to Z up), through the origin.
    renderer.addParametricGeometry(0, new Sphere(1.0));
    renderer.addParametricGeometry(1, new Sphere(1.0));
    renderer.addParametricGeometry(2,
        new InfinitePlane(Vector3Dd(0.0, 0.0, 1.0), Vector3Dd(0.0, 0.0, 0.0)));
}

bool
Main::saveImage(RGBImageUncompressed *image, const java::String &outputFile)
{
    if (image == nullptr) {
        fprintf(stderr, "Error reading the rendered image\n");
        return false;
    }
    const bool ok = ImageExporter::exportImage(outputFile, image);
    delete image;
    return ok;
}

int
Main::offlineExecution(const java::String &outputFile, int timingFrames)
{
    if (!initContext(false)) {
        return EXIT_CODE_VULKAN_ERROR;
    }
    loadScene();
    VkExtent2D size;
    size.width = IMAGE_WIDTH;
    size.height = IMAGE_HEIGHT;
    int exitCode = 0;
    if (!renderer.prepare(size)) {
        exitCode = EXIT_CODE_VULKAN_ERROR;
    }
    else if (!saveImage(renderer.renderToImage(), outputFile)) {
        exitCode = EXIT_CODE_IMAGE_ERROR;
    }
    else {
        renderer.printTraversalCounters();
        if (timingFrames > 0) {
            renderer.benchmarkTrace(timingFrames);
        }
    }
    renderer.destroy();
    context.deinit();
    return exitCode;
}

int
Main::interactiveExecution(const java::String &outputFile,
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
    if (window == nullptr || !initContext(true)) {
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

    loadScene();
    VkExtent2D size;
    size.width = static_cast<uint32_t>(windowOptions.getWindowWidth());
    size.height = static_cast<uint32_t>(windowOptions.getWindowHeight());
    int exitCode = 0;
    if (!renderer.prepare(size) ||
        !renderer.attachSurface(surface, size.width, size.height)) {
        exitCode = EXIT_CODE_VULKAN_ERROR;
    }
    else {
        cameraController = new CameraControllerAquynza(&camera);
        windowInteraction.attach(window, &renderer, cameraController);
        KeyboardInteraction::printUsage();
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();
            int width;
            int height;
            glfwGetWindowSize(window, &width, &height);
            if (width == 0 || height == 0) {
                glfwWaitEventsTimeout(0.05);
                continue;
            }
            renderer.updateAnimation();
            renderer.drawFrame();
            if (windowInteraction.takeScreenshotRequest()) {
                saveImage(renderer.readOffscreenImage(), outputFile);
            }
        }
    }

    renderer.printTraversalCounters();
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
Main::renderSceneFiles(const VulkanWhittedRaytracerOptions &options)
{
    MitSceneRenderer sceneRenderer;
    if (!sceneRenderer.init(options.getMethod() != RaytracingMethod::GPU_COMPUTE)) {
        return EXIT_CODE_VULKAN_ERROR;
    }
    sceneRenderer.setDoublePrecision(options.isDoublePrecision());
    sceneRenderer.setPolygonal(options.isPolygonal());
    if (options.shouldRaymarch()) {
        sceneRenderer.setRaymarching(options.getRaymarchingMethod(), options.getRaymarchingRegions());
    }
    sceneRenderer.setTimingFrames(options.getTimingFrames());
    int exitCode = 0;
    for (long int i = 0; i < options.getSceneFiles().size(); i++) {
        if (!sceneRenderer.render(options.getSceneFiles().get(i), options.getOutputFile(),
                options.getComparisonDirectory())) {
            exitCode = EXIT_CODE_IMAGE_ERROR;
        }
    }
    sceneRenderer.destroy();
    return exitCode;
}

int
Main::run(int argc, char **argv)
{
    VulkanWhittedRaytracerOptions options;
    WindowSystemOptions windowOptions(IMAGE_WIDTH, IMAGE_HEIGHT, "VulkanWhittedRaytracer", false);
    CommandLineParser parser("VulkanWhittedRaytracer", "[options] [SCENE.ray ...]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }

    options.takeOperands(result);
    if (options.getSceneFiles().size() > 0) {
        return renderSceneFiles(options);
    }

    configureCamera();
    requestedMethod = options.getMethod();
    renderer.setTraversalCountersEnabled(options.shouldPrintStatistics());
    renderer.getSettings().parametricGeometry = options.isParametric();
    renderer.getSettings().bounces = options.getBounces();
    renderer.setParametricTileSize(
        static_cast<uint32_t>(options.getParametricTileSize()));
    if (options.isOffline()) {
        return offlineExecution(options.getOutputFile(), options.getTimingFrames());
    }
    return interactiveExecution(options.getOutputFile(), windowOptions);
}

int
main(int argc, char **argv)
{
    Main application;
    return application.run(argc, argv);
}
