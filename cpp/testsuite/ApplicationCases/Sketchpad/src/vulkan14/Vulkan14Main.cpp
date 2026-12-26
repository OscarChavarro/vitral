#include <cstdio>
#ifndef GLFW_INCLUDE_VULKAN
#define GLFW_INCLUDE_VULKAN
#endif
#include <GLFW/glfw3.h>

#include "java/io/FileOutputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/gui/GlfwSystem.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

#include "common/SketchpadApplication.h"
#include "common/SketchpadApplicationOptions.h"
#include "vulkan14/ScopeWindow.h"
#include "vulkan14/Vulkan14Main.h"
#include "vulkan14/Vulkan14Options.h"

static const int DEFAULT_WIDTH = 1600;
static const int DEFAULT_HEIGHT = 1024;
static const double CAPTURE_FRAME_TIME = 1.0 / 60.0;
/** Compiled shaders of the library, from the folder of the program */
static const char *const SHADER_FOLDER = "../../../vulkan14/build/etc/spir-v";

void
Vulkan14Main::onGlfwError(int error, const char *descriptionRef)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, descriptionRef);
}

bool
Vulkan14Main::initContext(ScopeWindow &scope)
{
    VulkanContextCreateInfo info;
    uint32_t count = 0;
    const char **extensionsRef = glfwGetRequiredInstanceExtensions(&count);
    for ( uint32_t i = 0; i < count; i++ ) {
        info.addInstanceExtension(extensionsRef[i]);
    }
    info.addDeviceExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    portabilitySubset.requestOptional(info);
    if ( !context.initInstance(info) ) {
        return false;
    }
    java::ArrayList<uint32_t> devices;
    context.getCompatibleDevices(info, devices);
    if ( devices.isEmpty() || !context.initDevice(devices.get(0), info) ) {
        fprintf(stderr, "No Vulkan 1.4 device with graphics, compute and presentation\n");
        return false;
    }
    scope.getRenderer().init(context.vkDevice, context.vkPhysicalDevice,
        context.contextQueueGraphicsComputeTransfer.queue,
        context.contextQueueGraphicsComputeTransfer.familyIndex);
    return true;
}

int
Vulkan14Main::runWindow(SketchpadApplication &application, ScopeWindow &scope, const Vulkan14Options &options,
    const WindowSystemOptions &windowOptions)
{
    glfwSetErrorCallback(&Vulkan14Main::onGlfwError);
    GlfwSystem::prepareInitialization(windowOptions);
    if ( !glfwInit() || !glfwVulkanSupported() ) {
        fprintf(stderr, "There is no window system with Vulkan\n");
        glfwTerminate();
        return 1;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow *window = GlfwSystem::createWindow(windowOptions);
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    if ( window == nullptr || !initContext(scope) ||
        glfwCreateWindowSurface(context.vkInstance, window, nullptr, &surface) != VK_SUCCESS ) {
        fprintf(stderr, "The window can not be created\n");
        glfwTerminate();
        return 1;
    }
    int width = 0;
    int height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    const bool attached = scope.getRenderer().attachSurface(
        surface, static_cast<uint32_t>(width), static_cast<uint32_t>(height), options.useVsync());
    if ( attached ) {
        scope.attach(window);
        double previous = glfwGetTime();
        while ( !application.getShell().isQuitting() ) {
            glfwPollEvents();
            if ( glfwWindowShouldClose(window) ) {
                // The same question as the key: a drawing may not be saved
                glfwSetWindowShouldClose(window, GLFW_FALSE);
                application.getShell().perform(SketchpadAction::QUIT);
            }
            application.update();
            glfwGetFramebufferSize(window, &width, &height);
            const double now = glfwGetTime();
            const double elapsed = now - previous;
            previous = now;
            if ( width == 0 || height == 0 ) {
                glfwWaitEventsTimeout(0.05);
                continue;
            }
            scope.drawFrame(elapsed);
        }
    }
    scope.getRenderer().destroy();
    vkDestroySurfaceKHR(context.vkInstance, surface, nullptr);
    context.deinit();
    glfwDestroyWindow(window);
    glfwTerminate();
    return attached ? 0 : 1;
}

int
Vulkan14Main::runCapture(SketchpadApplication &application, ScopeWindow &scope, const Vulkan14Options &options,
    const WindowSystemOptions &windowOptions)
{
    VulkanSession session;
    if ( !session.init(false) ) {
        fprintf(stderr, "No Vulkan 1.4 device\n");
        return 1;
    }
    VulkanCrtRenderer &renderer = scope.getRenderer();
    renderer.init(session.getDevice(), session.getPhysicalDevice(), session.getQueue(),
        session.getQueueFamilyIndex());
    bool written = false;
    if ( renderer.attachOffscreen(static_cast<uint32_t>(windowOptions.getWindowWidth()),
             static_cast<uint32_t>(windowOptions.getWindowHeight())) ) {
        const double start = application.getWorkspace().getTime();
        for ( int i = 0; i < options.getCaptureFrames(); i++ ) {
            application.getShell().update(start + 1000.0 * CAPTURE_FRAME_TIME * i);
            scope.drawFrame(CAPTURE_FRAME_TIME);
        }
        /// OWN: deleted below.
        RGBImageUncompressed *image = renderer.readShownFrame();
        try {
            java::FileOutputStream stream(options.getCaptureFile().c_str());
            written = image != nullptr && ImagePersistence::exportPNG(stream, image);
        }
        catch ( const java::IOException & ) {
            // Reported below
        }
        delete image;
    }
    renderer.destroy();
    if ( !written ) {
        fprintf(stderr, "Cannot write the image %s\n", options.getCaptureFile().c_str());
    }
    return written ? 0 : 1;
}

int
Vulkan14Main::run(int argc, char **argv)
{
    SketchpadApplicationOptions options;
    Vulkan14Options displayOptions;
    WindowSystemOptions windowOptions(DEFAULT_WIDTH, DEFAULT_HEIGHT, "Sketchpad", false);
    CommandLineParser parser("SketchpadVulkan14", "[options]");
    parser.setDescription("Sketchpad on a simulated CRT, with Vulkan 1.4.");
    parser.enablePrintConfiguration();
    parser.addGroup(options);
    parser.addGroup(displayOptions);
    parser.addGroup(windowOptions);
    const CommandLineParseResult parsed = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, parsed, &exitCode) ) {
        return exitCode;
    }
    SketchpadApplication application(options, true);
    if ( !application.start(options) ) {
        return 1;
    }
    ScopeWindow scope(application.getShell());
    displayOptions.applyTo(scope.getDisplay());
    scope.getRenderer().getSpirvReader().addSearchPath(SHADER_FOLDER);
    return displayOptions.isCapture() ? runCapture(application, scope, displayOptions, windowOptions) :
        runWindow(application, scope, displayOptions, windowOptions);
}

int
main(int argc, char **argv)
{
    Vulkan14Main program;
    return program.run(argc, argv);
}
