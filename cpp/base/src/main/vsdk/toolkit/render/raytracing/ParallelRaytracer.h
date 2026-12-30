#ifndef __PARALLEL_RAYTRACER__
#define __PARALLEL_RAYTRACER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/statistics/RaymarchingStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferMode.h"

namespace java {
class ExecutorService;
}
class RGBImageUncompressed;
class RendererConfiguration;
class SceneIntersectorFactory;
class SimpleSceneSnapshot;
class ZBuffer;
class DepthBufferEncoder;

/**
Raytraces an image with as many threads as processors are available to the
process. The image is split in horizontal bands (see `RasterTileGenerator`),
several per thread, and each thread takes the next pending band when it
finishes one, so threads stay busy even if some areas of the image are much
more expensive than others. Each thread uses its own `SimpleRaytracer` over the
same (read only) scene snapshot, and writes disjoint rows of the image.

The threads are created once and reused by every call, so this class suits
interactive use (one image per frame). `dispose` (and the destructor) stops
them.

Optionally (see `setDepthBufferMode`), each call also exports the depth of
the primary ray of every pixel into a `ZBuffer` of the size of the image:
native ray distances, or depth values normalized as OpenGL would store them
for the same camera (with its near and far planes and the configured
`glDepthRange`), so the raytraced image can be composited with rasterized
geometry (see `DepthBufferMode`). Rows of the depth buffer follow the rows of
the image: row 0 is the top one. Unlike Java, the configuration methods are
not synchronized: call them from the thread that calls `execute`.

C++ counterpart of Java's `vsdk.toolkit.render.raytracing.ParallelRaytracer`.
*/
class ParallelRaytracer {
  private:
    /** Bands per thread: more bands balance the load better */
    static const int BANDS_PER_THREAD = 8;

    int numberOfThreads;
    /// OWN: deleted in `ParallelRaytracer::dispose`.
    java::ExecutorService* executorService;

    DepthBufferMode depthBufferMode;
    double openGlDepthRangeNear;
    double openGlDepthRangeFar;
    /// Depth buffer of the last `execute` call, reused while its size fits
    /// OWN: deleted in `ParallelRaytracer::execute`, `ParallelRaytracer::setDepthBufferMode`,
    /// `ParallelRaytracer::~ParallelRaytracer`.
    ZBuffer* depthBuffer;
    /// Rays of the last `execute` call, summed over the threads
    RenderRayStatistics rayStatistics;
    RaymarchingStatistics marchingStatistics;

    /// BORROW: given to `setIntersectorFactory`, whose caller keeps it alive while it is set; never
    /// deleted here.
    const SceneIntersectorFactory* intersectorFactoryRef;
    bool shadowsEnabled;
    bool reflectionEnabled;
    bool refractionEnabled;

    /// BORROW: `resultingImageRef`: kept in attribute `resultingImageRef`, `imageRef` (see its
    /// owner); never deleted here.
    /// BORROW: `outDepthRef`: kept in attribute `depthBufferRef` (see its owner); never deleted
    /// here.
    /// BORROW: `depthEncoderRef`: kept in attribute `depthEncoderRef` (see its owner); never
    /// deleted here.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `rendererConfigurationRef` (see its
    /// owner); never deleted here.
    /// BORROW: `sceneSnapshotRef`: kept in attribute `sceneSnapshotRef` (see its owner); never
    /// deleted here.
    void executeWithEncoder(
        RGBImageUncompressed* resultingImageRef,
        ZBuffer* outDepthRef,
        const DepthBufferEncoder* depthEncoderRef,
        const RendererConfiguration* rendererConfigurationRef,
        SimpleSceneSnapshot* sceneSnapshotRef,
        bool reportProgress);

    /// BORROW (return): attribute `executorService`; never deleted by the caller.
    java::ExecutorService* getExecutorService();
    static int availableProcessors();
    static long long calculateTotalProgressElements(
        const java::ArrayList<RasterTileArea>& generatedTiles);
    /// BORROW: `argRef`: valid during the call; never deleted here.
    /// BORROW (return): always null.
    static void* progressConsumerMain(void* argRef);

    // Threads are owned: copying would share them
    ParallelRaytracer(const ParallelRaytracer& other);
    ParallelRaytracer& operator=(const ParallelRaytracer& other);

  public:
    /**
    Creates a raytracer with one thread per available processor.
    */
    ParallelRaytracer();

    /**
    @param numberOfThreads number of threads to render with (at least 1)
    */
    explicit ParallelRaytracer(int numberOfThreads);

    ~ParallelRaytracer();

    /**
    @return number of threads used to render
    */
    int getNumberOfThreads() const;

    /**
    @return rays traced by the last `execute` call, summed over its threads
    (see `SimpleRaytracer::getRayStatistics`)
    */
    const RenderRayStatistics& getRayStatistics() const;

    /** @return steps of the last `execute` call, when the intersectors advance by steps */
    const RaymarchingStatistics& getMarchingStatistics() const;

    /**
    @param newIntersectorFactoryRef creates what finds the bodies, one for each
    band of the image and from several threads at the same time; null for the
    intersections of the bodies, as in `SimpleRaytracer`
    */
    /// BORROW: `newIntersectorFactoryRef`: kept in attribute `intersectorFactoryRef` (see its
    /// owner); never deleted here.
    void setIntersectorFactory(const SceneIntersectorFactory* newIntersectorFactoryRef);
    /// BORROW (return): attribute `intersectorFactoryRef`; never deleted by the caller.
    const SceneIntersectorFactory* getIntersectorFactory() const;

    /** Effects of secondary rays, all enabled by default (see `SimpleRaytracer`) */
    void setShadowsEnabled(bool enabled);
    bool areShadowsEnabled() const;
    void setReflectionEnabled(bool enabled);
    bool isReflectionEnabled() const;
    void setRefractionEnabled(bool enabled);
    bool isRefractionEnabled() const;

    /**
    Selects whether (and how) the next `execute` calls export a depth buffer.
    @param mode kind of depth buffer
    */
    void setDepthBufferMode(DepthBufferMode mode);

    /**
    @return kind of depth buffer exported by `execute`
    */
    DepthBufferMode getDepthBufferMode() const;

    /**
    Sets the mapping from normalized device depth to window depth used by
    `DepthBufferMode::OPENGL_DEPTH`, as `glDepthRange`. By default [0, 1].
    @param nearValue window depth of the near plane
    @param farValue window depth of the far plane
    */
    void setOpenGlDepthRange(double nearValue, double farValue);

    /**
    @return window depth of the near plane for `DepthBufferMode::OPENGL_DEPTH`
    */
    double getOpenGlDepthRangeNear() const;

    /**
    @return window depth of the far plane for `DepthBufferMode::OPENGL_DEPTH`
    */
    double getOpenGlDepthRangeFar() const;

    /**
    @return depth buffer filled by the last `execute` call, of the size of
    its image, or null if the depth buffer mode is `NONE` or nothing was
    rendered yet. It is owned by this raytracer and reused (overwritten) by
    the next calls.
    */
    /// BORROW (return): attribute `depthBuffer`; never deleted by the caller.
    ZBuffer* getDepthBuffer() const;

    /**
    Raytraces the scene into the whole image, returning when it is complete.
    @param resultingImageRef image to fill; its size gives the resolution
    @param rendererConfigurationRef quality settings
    @param sceneSnapshotRef scene to render, seen from its camera snapshot
    @param reportProgress true to report in the console the number of
    threads and the progress
    */
    /// BORROW: `resultingImageRef`: kept in attribute `resultingImageRef`, `imageRef` (see its
    /// owner); never deleted here.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `rendererConfigurationRef` (see its
    /// owner); never deleted here.
    /// BORROW: `sceneSnapshotRef`: kept in attribute `sceneSnapshotRef` (see its owner); never
    /// deleted here.
    void execute(
        RGBImageUncompressed* resultingImageRef,
        const RendererConfiguration* rendererConfigurationRef,
        SimpleSceneSnapshot* sceneSnapshotRef,
        bool reportProgress);

    /**
    Raytraces the scene into the whole image and into a depth buffer given by
    the caller, independently of the configured depth buffer mode.
    @param resultingImageRef image to fill; its size gives the resolution
    @param outDepthRef depth buffer of the size of the image to fill
    @param depthMode kind of depth values to write; `NONE` leaves `outDepthRef`
    untouched
    @param rendererConfigurationRef quality settings
    @param sceneSnapshotRef scene to render, seen from its camera snapshot
    @param reportProgress true to report in the console the number of
    threads and the progress
    */
    /// BORROW: `resultingImageRef`: kept in attribute `resultingImageRef`, `imageRef` (see its
    /// owner); never deleted here.
    /// BORROW: `outDepthRef`: kept in attribute `depthBufferRef` (see its owner); never deleted
    /// here.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `rendererConfigurationRef` (see its
    /// owner); never deleted here.
    /// BORROW: `sceneSnapshotRef`: kept in attribute `sceneSnapshotRef` (see its owner); never
    /// deleted here.
    void execute(
        RGBImageUncompressed* resultingImageRef,
        ZBuffer* outDepthRef,
        DepthBufferMode depthMode,
        const RendererConfiguration* rendererConfigurationRef,
        SimpleSceneSnapshot* sceneSnapshotRef,
        bool reportProgress);

    /**
    Stops the threads. The next `execute` creates them again.
    */
    void dispose();
};

#endif
