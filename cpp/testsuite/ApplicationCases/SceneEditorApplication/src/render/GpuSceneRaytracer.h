#ifndef __GPU_SCENE_RAYTRACER__
#define __GPU_SCENE_RAYTRACER__

#include "java/lang/String.h"

class RaymarchingConfiguration;
class RendererConfiguration;
class RGBImageUncompressed;
class SimpleSceneSnapshot;
class ZBuffer;

/**
The raytracer of the viewports in the modes
`Viewport::RENDER_MODE_GPU_RAYTRACING` and `Viewport::RENDER_MODE_GPU_SDF`,
without naming its technology: the variants of the editor built without one
simply have none (see `Scene::setGpuRaytracer`).
*/
class GpuSceneRaytracer {
public:
    /** Who finds the intersections */
    enum Method {
        /** The ray tracing hardware if there is some, or compute shaders */
        METHOD_AUTO,
        METHOD_HARDWARE,
        METHOD_COMPUTE
    };

    virtual ~GpuSceneRaytracer() {}

    /**
    Opens the device the first time it is called.
    @return false if this machine can not raytrace in the GPU: see
    `getStatus`
    */
    virtual bool isAvailable() = 0;

    /**
    @return the name of the device and the method in use, or the reason why
    it is not available
    */
    virtual java::String getStatus() const = 0;
    /**
    @return the same for `raymarch`
    */
    virtual java::String getRaymarchingStatus() const = 0;

    /**
    @param method the method wanted: without the hardware, the hardware one
    is the compute one
    */
    virtual void setMethod(Method method) = 0;
    virtual Method getMethod() const = 0;

    /**
    Raytraces a scene.
    @param image image to fill; its size gives the resolution
    @param depth null, or depth buffer of the size of the image to fill with
    window space depth values, as OpenGL stores them
    @param configuration quality settings
    @param snapshot scene to render, seen from its camera snapshot
    @param generation a number that changes with the content of the scene
    (`DrawingArea::getContentGeneration`): with the last one, the copy of the
    scene that the device already has is used
    @return false if the scene can not be raytraced: see `getFailure`
    */
    virtual bool execute(RGBImageUncompressed* image, ZBuffer* depth,
                         const RendererConfiguration* configuration,
                         SimpleSceneSnapshot* snapshot,
                         long long generation) = 0;

    /**
    Renders a scene by raymarching, with the parameters of `execute`. It is
    always done by compute shaders. The bodies without a signed distance are
    left out.
    @param marching how the rays advance
    @return false if the device failed: see `getFailure`
    */
    virtual bool raymarch(RGBImageUncompressed* image, ZBuffer* depth,
                          const RendererConfiguration* configuration,
                          const RaymarchingConfiguration& marching,
                          SimpleSceneSnapshot* snapshot,
                          long long generation) = 0;

    /**
    @return why the last `execute` or `raymarch` failed
    */
    virtual java::String getFailure() const = 0;
};

#endif
