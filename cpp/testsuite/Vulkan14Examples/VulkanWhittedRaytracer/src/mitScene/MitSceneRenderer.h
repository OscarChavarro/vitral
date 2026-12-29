#ifndef __MIT_SCENE_RENDERER__
#define __MIT_SCENE_RENDERER__

#include "java/lang/String.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
#include "vsdk/toolkit/render/vulkan14/session/VulkanSession.h"

class RGBImageUncompressed;
class RendererConfiguration;
class SimpleScene;
class SimpleSceneSnapshot;

/**
Renders scene files (`.ray`, see `ReaderMitScene`) with the raytracer of the
library that follows the one of the CPU (`VulkanSimpleRaytracer`), or with its
raymarcher (`VulkanSimpleRaymarcher`), without a window, and compares the images
with those of the CPU.
*/
class MitSceneRenderer {
  private:
    VulkanSession session;
    bool doublePrecision;
    bool polygonal;
    bool raymarched;
    RaymarchingConfiguration marching;
    int timingFrames;

    static void configure(SimpleScene &scene, RendererConfiguration &outConfiguration);
    static java::String baseName(const java::String &fileName);
    double renderInCpu(const RendererConfiguration &configuration, SimpleSceneSnapshot &snapshot,
        RGBImageUncompressed &outImage) const;
    bool compare(const java::String &name, const java::String &directory,
        const RendererConfiguration &configuration, SimpleSceneSnapshot &snapshot,
        RGBImageUncompressed &image);

  public:
    MitSceneRenderer();

    /** @return false without a device that can be used */
    bool init(bool isRayTracingWanted);
    void setDoublePrecision(bool value);
    /** See `RendererConfiguration::setUsePolygonalApproximationOnGpu` */
    void setPolygonal(bool value);
    /** Signed distances instead of intersections, in the device and in the CPU */
    void setRaymarching(RaymarchingMethod method, int regionLevels);
    /** Repetitions of each image; the least time is the one that is printed */
    void setTimingFrames(int value);

    /**
    Renders a scene.
    @param outputFile image to write; not used when comparing
    @param comparisonDirectory empty, or folder that receives the images of the
    device, of the CPU, and their difference: <scene>-gpu.png, -cpu.png and
    -difference.png
    @return false when the scene cannot be read, rendered or saved
    */
    bool render(const java::String &sceneFile, const java::String &outputFile,
        const java::String &comparisonDirectory);
    void destroy();
};

#endif
