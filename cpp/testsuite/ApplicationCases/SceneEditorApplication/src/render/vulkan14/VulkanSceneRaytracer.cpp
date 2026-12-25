#include "java/lang/RuntimeException.h"
#include "java/util/ArrayList.txx"

#include "render/vulkan14/VulkanSceneRaytracer.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"
#include "vsdk/toolkit/render/vulkan14/debug/VulkanError.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

const char* const VulkanSceneRaytracer::SHADER_FOLDER =
    "../../../vulkan14/build/etc/spir-v";

/**
While it exists, the errors of Vulkan are exceptions: by default they end the
program, and the editor has to go on without the device.
*/
class VulkanErrorsAsExceptions {
private:
    static void report(VkResult result, const char* file, int32_t line,
                       const char* message)
    {
        (void)file;
        (void)line;
        if ( result < 0 ) {
            throw java::RuntimeException(message != nullptr ? message :
                "error of the Vulkan device");
        }
    }

public:
    VulkanErrorsAsExceptions()
    {
        VulkanError::setCheckResultHook(report);
    }

    ~VulkanErrorsAsExceptions()
    {
        VulkanError::setCheckResultHook(nullptr);
    }
};

VulkanSceneRaytracer::VulkanSceneRaytracer()
    : session(nullptr), raytracer(nullptr), sessionTried(false),
      method(METHOD_AUTO), deviceFailed(false), heldSceneValid(false), heldGeneration(0),
      heldBackground(nullptr)
{
}

VulkanSceneRaytracer::~VulkanSceneRaytracer()
{
    delete raytracer;
    delete session;
}

void VulkanSceneRaytracer::openDevice()
{
    session = new VulkanSession();
    session->getSpirvReader().addSearchPath(SHADER_FOLDER);
    if ( session->init(true) ) {
        raytracer = new VulkanSimpleRaytracer(*session);
        setMethod(method);
    }
    else {
        delete session;
        session = nullptr;
    }
}

/**
After an error the state of the device is unknown, and releasing its objects
could fail again: they are left to the end of the process.
*/
void VulkanSceneRaytracer::abandonDevice(const java::String& reason)
{
    raytracer = nullptr;
    session = nullptr;
    heldSceneValid = false;
    deviceFailed = true;
    failure = reason;
}

bool VulkanSceneRaytracer::isAvailable()
{
    if ( !sessionTried ) {
        sessionTried = true;
        const VulkanErrorsAsExceptions errors;
        try {
            openDevice();
        }
        catch ( const java::Exception& e ) {
            abandonDevice(e.getMessage());
        }
    }
    return raytracer != nullptr;
}

java::String VulkanSceneRaytracer::getStatus() const
{
    if ( raytracer == nullptr ) {
        return deviceFailed ? failure : java::String("no Vulkan 1.4 device");
    }
    const bool hardware =
        method != METHOD_COMPUTE && session->isRayTracingEnabled();
    return session->getDeviceName() + (hardware ? ", rtx" : ", gpu-compute");
}

void VulkanSceneRaytracer::setMethod(Method method)
{
    this->method = method;
    heldSceneValid = false;
    if ( raytracer != nullptr ) {
        raytracer->setHardwareRayTracing(method != METHOD_COMPUTE);
    }
}

GpuSceneRaytracer::Method VulkanSceneRaytracer::getMethod() const
{
    return method;
}

bool VulkanSceneRaytracer::execute(RGBImageUncompressed* image, ZBuffer* depth,
                                   const RendererConfiguration* configuration,
                                   SimpleSceneSnapshot* snapshot,
                                   long long generation)
{
    if ( !isAvailable() ) {
        failure = getStatus();
        return false;
    }
    const VulkanErrorsAsExceptions errors;
    try {
        return raytrace(image, depth, configuration, snapshot, generation);
    }
    catch ( const java::Exception& e ) {
        abandonDevice(e.getMessage());
        return false;
    }
}

bool VulkanSceneRaytracer::raytrace(RGBImageUncompressed* image, ZBuffer* depth,
                                    const RendererConfiguration* configuration,
                                    SimpleSceneSnapshot* snapshot,
                                    long long generation)
{
    if ( !heldSceneValid || heldGeneration != generation ||
         heldBackground != snapshot->getBackground() ||
         heldConfiguration.compareTo(*configuration) != 0 ) {
        heldSceneValid = raytracer->setScene(*snapshot, *configuration);
        if ( !heldSceneValid ) {
            const java::ArrayList<java::String> missing =
                raytracer->getUnsupportedFeatures();
            failure = missing.size() > 0 ? missing.get(0) :
                java::String("the device could not load the scene");
            return false;
        }
        heldGeneration = generation;
        heldBackground = snapshot->getBackground();
        heldConfiguration.cloneFrom(*configuration);
    }
    if ( !raytracer->execute(*snapshot->getCameraSnapshot(), *image,
             depth != nullptr ? DepthBufferMode::OPENGL_DEPTH :
                                DepthBufferMode::NONE, depth) ) {
        failure = "the device could not raytrace the image";
        heldSceneValid = false;
        return false;
    }
    return true;
}

java::String VulkanSceneRaytracer::getFailure() const
{
    return failure;
}
