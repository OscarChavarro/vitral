#ifndef __VULKAN_SCENE_RAYTRACER__
#define __VULKAN_SCENE_RAYTRACER__

#include "render/GpuSceneRaytracer.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

class Background;
class VulkanSession;
class VulkanSimpleRaymarcher;
class VulkanSimpleRaytracer;

/**
Raytracing and raymarching with Vulkan 1.4 (`VulkanSimpleRaytracer`,
`VulkanSimpleRaymarcher`). Nothing is done with
Vulkan until the user asks for it, and a machine without a device only
disables the mode.
*/
class VulkanSceneRaytracer : public GpuSceneRaytracer {
private:
    /// From the folder of the application, as its other resources
    static const char* const SHADER_FOLDER;

    /// What one of the renderers has in the device
    struct HeldScene {
        bool valid;
        long long generation;
        const Background* background;
        RendererConfiguration configuration;

        HeldScene() : valid(false), generation(0), background(nullptr) {}
    };

    VulkanSession* session;
    VulkanSimpleRaytracer* raytracer;
    VulkanSimpleRaymarcher* raymarcher;
    bool sessionTried;
    Method method;
    java::String failure;
    /// An error of the device ended its use, for the rest of the session
    bool deviceFailed;

    HeldScene raytracedScene;
    HeldScene raymarchedScene;

    void openDevice();
    bool render(VulkanSimpleRaytracer& renderer, HeldScene& held,
                RGBImageUncompressed* image, ZBuffer* depth,
                const RendererConfiguration* configuration,
                SimpleSceneSnapshot* snapshot, long long generation);
    void abandonDevice(const java::String& reason);

    VulkanSceneRaytracer(const VulkanSceneRaytracer&);
    VulkanSceneRaytracer& operator=(const VulkanSceneRaytracer&);

public:
    VulkanSceneRaytracer();
    ~VulkanSceneRaytracer() override;

    bool isAvailable() override;
    java::String getStatus() const override;
    java::String getRaymarchingStatus() const override;
    void setMethod(Method method) override;
    Method getMethod() const override;
    bool execute(RGBImageUncompressed* image, ZBuffer* depth,
                 const RendererConfiguration* configuration,
                 SimpleSceneSnapshot* snapshot,
                 long long generation) override;
    bool raymarch(RGBImageUncompressed* image, ZBuffer* depth,
                  const RendererConfiguration* configuration,
                  const RaymarchingConfiguration& marching,
                  SimpleSceneSnapshot* snapshot,
                  long long generation) override;
    java::String getFailure() const override;
};

#endif
