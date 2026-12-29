//= References:                                                             =
//= [HART1989b] Hart, John C., Sandin, Daniel J. and Kauffman, Louis H.     =
//=     "Ray Tracing Deterministic 3-D Fractals", Computer Graphics 23(3),  =
//=     SIGGRAPH '89 Proceedings, 1989.                                     =
//=     PDF: doc/references/[HART1989b]_*.pdf                               =
//= [PERL1989] Perlin, Ken and Hoffert, Eric M. "Hypertexture", Computer    =
//=     Graphics 23(3), SIGGRAPH '89 Proceedings, 1989.                     =
//=     PDF: doc/references/[PERL1989]_*.pdf                                =

#ifndef __PARALLEL_RAYMARCHER__
#define __PARALLEL_RAYMARCHER__

#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"

class RendererConfiguration;
class RGBImageUncompressed;
class SimpleSceneSnapshot;
class ZBuffer;

/**
The image of `SimpleRaymarcher`, pixel by pixel, computed by several threads.

Each pixel is independent of the other ones, so the image is divided among
processors that share nothing but the scene, as in [PERL1989] ("Parallel
Rendering") and [HART1989b] section 7.1, both with 64 processors.

Departure from the papers: they give to each processor a fixed part of the
pixels, interleaved in [PERL1989] to balance the load. Here the image is
divided in bands of rows and each thread takes the next pending one, which is
what `ParallelRaytracer` does; its threads are kept between images.
*/
class ParallelRaymarcher {
  private:
    RaymarchingConfiguration configuration;
    ParallelRaytracer renderer;

    // Threads are owned: copying would share them
    ParallelRaymarcher(const ParallelRaymarcher& other);
    ParallelRaymarcher& operator=(const ParallelRaymarcher& other);

  public:
    /** One thread per available processor */
    ParallelRaymarcher();
    /** @param numberOfThreads at least 1 */
    explicit ParallelRaymarcher(int numberOfThreads);

    int getNumberOfThreads() const { return renderer.getNumberOfThreads(); }

    const RaymarchingConfiguration& getConfiguration() const { return configuration; }
    void setConfiguration(const RaymarchingConfiguration& newConfiguration) { configuration = newConfiguration; }

    /** Shadows are enabled by default; without them every light arrives */
    bool areShadowsEnabled() const { return renderer.areShadowsEnabled(); }
    void setShadowsEnabled(bool enabled) { renderer.setShadowsEnabled(enabled); }

    /** Reflection is enabled by default; without it its light is missing */
    bool isReflectionEnabled() const { return renderer.isReflectionEnabled(); }
    void setReflectionEnabled(bool enabled) { renderer.setReflectionEnabled(enabled); }

    /** Refraction is enabled by default; without it its light is missing */
    bool isRefractionEnabled() const { return renderer.isRefractionEnabled(); }
    void setRefractionEnabled(bool enabled) { renderer.setRefractionEnabled(enabled); }

    /** Totals of the last image, over its threads */
    const RenderRayStatistics& getRayStatistics() const { return renderer.getRayStatistics(); }
    const RaymarchingStatistics& getMarchingStatistics() const { return renderer.getMarchingStatistics(); }

    /**
    Renders a complete image, and returns when it is complete.
    @param inoutImageRef image to fill; its size gives the resolution
    @param reportProgress true to report the progress in the console
    @param outDepthRef depth buffer of the size of the image, or null
    @param depthMode content of the depth buffer
    */
    /// BORROW: `inoutImageRef`, `qualityRef`, `sceneSnapshotRef`, `outDepthRef`: valid during the
    /// call; never deleted here.
    void execute(RGBImageUncompressed* inoutImageRef, const RendererConfiguration* qualityRef,
        SimpleSceneSnapshot* sceneSnapshotRef, bool reportProgress, ZBuffer* outDepthRef = nullptr,
        DepthBufferMode depthMode = DepthBufferMode::NONE);

    /** Stops the threads; the next `execute` creates them again */
    void dispose() { renderer.dispose(); }
};

#endif
