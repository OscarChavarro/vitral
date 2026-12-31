#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Runtime.h"
#include "java/lang/Thread.h"
#include "java/util/ArrayList.txx"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/stream/IntStream.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitor.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorConsumer.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorEvent.h"
#include "vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/ZBuffer.h"
#include "vsdk/toolkit/render/raytracing/DepthBufferEncoder.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/RasterTileArea.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerationStrategy.h"
#include "vsdk/toolkit/render/raytracing/RasterTileGenerator.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "java/lang/Exception.h"

/** The body of the thread that shows the progress */
class ParallelRaytracerProgressTask : public Runnable {
  private:
    /// BORROW: consumer of the `executeWithEncoder` call, which joins the thread before it ends.
    ParallelProgressMonitorConsumer* consumerRef;

  public:
    /// BORROW: `inConsumerRef`: kept in attribute `consumerRef`; never deleted here.
    explicit ParallelRaytracerProgressTask(ParallelProgressMonitorConsumer* inConsumerRef)
        : consumerRef(inConsumerRef) {}

    virtual void run() { consumerRef->run(); }
};

/**
The work of each thread: with a raytracer of its own, takes tiles until there
are none
*/
class ParallelRaytracerTileWorker : public IntConsumer {
  private:
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    ConcurrentLinkedQueue<RasterTileArea>* pendingTilesRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    RGBImageUncompressed* resultingImageRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    ZBuffer* depthBufferRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    const DepthBufferEncoder* depthEncoderRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    const RendererConfiguration* rendererConfigurationRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    SimpleSceneSnapshot* sceneSnapshotRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    ProgressMonitor* progressReporterRef;
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    ArrayList<RenderRayStatistics>* rayStatisticsRef; // A slot for each worker, read after the loop

  public:
    /// BORROW: `pendingTilesRef`: kept in attribute `pendingTilesRef` (see its owner); never
    /// deleted here.
    /// BORROW: `resultingImageRef`: kept in attribute `resultingImageRef` (see its owner); never
    /// deleted here.
    /// BORROW: `depthBufferRef`: kept in attribute `depthBufferRef` (see its owner); never deleted
    /// here.
    /// BORROW: `depthEncoderRef`: kept in attribute `depthEncoderRef` (see its owner); never
    /// deleted here.
    /// BORROW: `rendererConfigurationRef`: kept in attribute `rendererConfigurationRef` (see its
    /// owner); never deleted here.
    /// BORROW: `sceneSnapshotRef`: kept in attribute `sceneSnapshotRef` (see its owner); never
    /// deleted here.
    /// BORROW: `progressReporterRef`: kept in attribute `progressReporterRef` (see its owner);
    /// never deleted here.
    /// BORROW: `rayStatisticsRef`: kept in attribute `rayStatisticsRef` (see its owner); never
    /// deleted here.
    ParallelRaytracerTileWorker(ConcurrentLinkedQueue<RasterTileArea>* pendingTilesRef,
               RGBImageUncompressed* resultingImageRef,
               ZBuffer* depthBufferRef,
               const DepthBufferEncoder* depthEncoderRef,
               const RendererConfiguration* rendererConfigurationRef,
               SimpleSceneSnapshot* sceneSnapshotRef,
               ProgressMonitor* progressReporterRef,
               ArrayList<RenderRayStatistics>* rayStatisticsRef)
        : pendingTilesRef(pendingTilesRef),
          resultingImageRef(resultingImageRef),
          depthBufferRef(depthBufferRef),
          depthEncoderRef(depthEncoderRef),
          rendererConfigurationRef(rendererConfigurationRef),
          sceneSnapshotRef(sceneSnapshotRef),
          progressReporterRef(progressReporterRef),
          rayStatisticsRef(rayStatisticsRef)
    {
    }

    virtual void accept(long worker)
    {
        RasterTileArea tile(resultingImageRef, 0, 0,
            resultingImageRef->getXSize(), resultingImageRef->getYSize());
        SimpleRaytracer raytracer;

        while ( pendingTilesRef->poll(&tile) ) {
            raytracer.execute(resultingImageRef,
                              rendererConfigurationRef,
                              sceneSnapshotRef,
                              progressReporterRef,
                              depthBufferRef,
                              depthEncoderRef,
                              tile.getStartX(),
                              tile.getStartY(),
                              tile.getEndX(),
                              tile.getEndY());
        }
        rayStatisticsRef->get(worker) = raytracer.getRayStatistics();
    }
};

ParallelRaytracer::ParallelRaytracer()
    : numberOfThreads(Runtime::getRuntime().availableProcessors()),
      depthBufferMode(DepthBufferMode::NONE),
      openGlDepthRangeNear(0.0),
      openGlDepthRangeFar(1.0),
      depthBuffer(0),
      rayStatistics()
{
}

ParallelRaytracer::ParallelRaytracer(int numberOfThreads)
    : numberOfThreads(numberOfThreads),
      depthBufferMode(DepthBufferMode::NONE),
      openGlDepthRangeNear(0.0),
      openGlDepthRangeFar(1.0),
      depthBuffer(0),
      rayStatistics()
{
    if ( numberOfThreads <= 0 ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "ParallelRaytracer",
            "numberOfThreads must be > 0");
        throw IllegalArgumentException("numberOfThreads must be > 0");
    }
}

ParallelRaytracer::~ParallelRaytracer()
{
    delete depthBuffer;
}

void ParallelRaytracer::setDepthBufferMode(DepthBufferMode mode)
{
    depthBufferMode = mode;
    if ( depthBufferMode == DepthBufferMode::NONE ) {
        delete depthBuffer;
        depthBuffer = 0;
    }
}

DepthBufferMode ParallelRaytracer::getDepthBufferMode() const
{
    return depthBufferMode;
}

void ParallelRaytracer::setOpenGlDepthRange(double nearValue, double farValue)
{
    openGlDepthRangeNear = nearValue;
    openGlDepthRangeFar = farValue;
}

double ParallelRaytracer::getOpenGlDepthRangeNear() const
{
    return openGlDepthRangeNear;
}

double ParallelRaytracer::getOpenGlDepthRangeFar() const
{
    return openGlDepthRangeFar;
}

ZBuffer* ParallelRaytracer::getDepthBuffer() const
{
    return depthBuffer;
}

int ParallelRaytracer::getNumberOfThreads() const
{
    return numberOfThreads;
}

const RenderRayStatistics& ParallelRaytracer::getRayStatistics() const
{
    return rayStatistics;
}

long long ParallelRaytracer::calculateTotalProgressElements(
    const ArrayList<RasterTileArea>& generatedTiles)
{
    long long totalElements = 0;

    for ( long int i = 0; i < generatedTiles.size(); i++ ) {
        totalElements += generatedTiles.get(i).getHeight();
    }
    return totalElements;
}

void ParallelRaytracer::execute(
    RGBImageUncompressed* resultingImageRef,
    const RendererConfiguration* rendererConfigurationRef,
    SimpleSceneSnapshot* sceneSnapshotRef,
    BOOLEAN reportProgress)
{
    if ( resultingImageRef->getXSize() <= 0 || resultingImageRef->getYSize() <= 0 ) {
        return;
    }
    if ( depthBufferMode == DepthBufferMode::NONE ) {
        executeWithEncoder(resultingImageRef, 0, 0, rendererConfigurationRef,
            sceneSnapshotRef, reportProgress);
        return;
    }
    if ( depthBuffer == 0 ||
         depthBuffer->getXSize() != resultingImageRef->getXSize() ||
         depthBuffer->getYSize() != resultingImageRef->getYSize() ) {
        delete depthBuffer;
        depthBuffer = new ZBuffer(resultingImageRef->getXSize(),
            resultingImageRef->getYSize());
    }
    DepthBufferEncoder depthEncoder(depthBufferMode,
        sceneSnapshotRef->getCameraSnapshot(), openGlDepthRangeNear, openGlDepthRangeFar);
    executeWithEncoder(resultingImageRef, depthBuffer, &depthEncoder,
        rendererConfigurationRef, sceneSnapshotRef, reportProgress);
}

void ParallelRaytracer::execute(
    RGBImageUncompressed* resultingImageRef,
    ZBuffer* outDepthRef,
    DepthBufferMode depthMode,
    const RendererConfiguration* rendererConfigurationRef,
    SimpleSceneSnapshot* sceneSnapshotRef,
    BOOLEAN reportProgress)
{
    if ( outDepthRef == 0 || depthMode == DepthBufferMode::NONE ) {
        executeWithEncoder(resultingImageRef, 0, 0, rendererConfigurationRef,
            sceneSnapshotRef, reportProgress);
        return;
    }
    if ( outDepthRef->getXSize() != resultingImageRef->getXSize() ||
         outDepthRef->getYSize() != resultingImageRef->getYSize() ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "execute",
            "Depth buffer size must match the image size");
        throw IllegalArgumentException("Depth buffer size must match the image size");
    }
    DepthBufferEncoder depthEncoder(depthMode,
        sceneSnapshotRef->getCameraSnapshot(), openGlDepthRangeNear, openGlDepthRangeFar);
    executeWithEncoder(resultingImageRef, outDepthRef, &depthEncoder,
        rendererConfigurationRef, sceneSnapshotRef, reportProgress);
}

void ParallelRaytracer::executeWithEncoder(
    RGBImageUncompressed* resultingImageRef,
    ZBuffer* outDepthRef,
    const DepthBufferEncoder* depthEncoderRef,
    const RendererConfiguration* rendererConfigurationRef,
    SimpleSceneSnapshot* sceneSnapshotRef,
    BOOLEAN reportProgress)
{
    if ( resultingImageRef->getXSize() <= 0 || resultingImageRef->getYSize() <= 0 ) {
        return;
    }
    RasterTileGenerator tileGenerator(
        RasterTileGenerationStrategy::LINEAR,
        resultingImageRef,
        resultingImageRef->getXSize(),
        resultingImageRef->getYSize(),
        numberOfThreads * BANDS_PER_THREAD);
    ArrayList<RasterTileArea> generatedTiles = tileGenerator.getTiles();
    ConcurrentLinkedQueue<RasterTileArea> pendingTiles(generatedTiles);

    ConcurrentLinkedQueue<ParallelProgressMonitorEvent> progressEvents;
    ParallelProgressMonitorProducer producer(&progressEvents);
    ParallelProgressMonitorConsumer consumer(&progressEvents);
    /// BORROW: `producer`; valid in this function; never deleted here.
    ProgressMonitor* progressReporterRef = 0;

#ifdef VITRAL_WITH_POSIX_THREADS
    ParallelRaytracerProgressTask consumerTask(&consumer);
    Thread consumerThread(&consumerTask);
#endif

    if ( reportProgress ) {
        printf("Starting parallel raytracing with %d threads.\n", numberOfThreads);
        producer.init(calculateTotalProgressElements(generatedTiles));
        progressReporterRef = &producer;
#ifdef VITRAL_WITH_POSIX_THREADS
        consumerThread.start();
#endif
    }

    // Built here, before the workers start: their own calls only read.
    SimpleRaytracer::prepareAccelerationStructures(
        sceneSnapshotRef->getSimpleBodies(), rendererConfigurationRef);
    sceneSnapshotRef->prepare();

    long i;
    rayStatistics.clear();
    ArrayList<RenderRayStatistics> workerRayStatistics;
    for ( i = 0; i < numberOfThreads; i++ ) {
        workerRayStatistics.add(RenderRayStatistics());
    }

    ParallelRaytracerTileWorker renderTiles(
        &pendingTiles,
        resultingImageRef,
        depthEncoderRef != 0 ? outDepthRef : 0,
        depthEncoderRef,
        rendererConfigurationRef,
        sceneSnapshotRef,
        progressReporterRef,
        &workerRayStatistics);

    BOOLEAN failed = FALSE;
    String failure;
    try {
        IntStream::range(0, numberOfThreads).parallel().forEach(renderTiles);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const Exception& e ) {
        failed = TRUE;
        failure = String("Parallel raytracing failed: ").concat(e.getMessage().c_str());
    }
#endif

    for ( i = 0; i < numberOfThreads; i++ ) {
        rayStatistics.add(workerRayStatistics.get(i));
    }

    if ( reportProgress ) {
        producer.finish();
#ifdef VITRAL_WITH_POSIX_THREADS
        consumerThread.join();
#else
        consumer.run();
#endif
    }

    if ( failed ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "execute", failure.c_str());
        throw IllegalStateException(failure);
    }
    if ( !pendingTiles.isEmpty() ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "execute",
            "Parallel raytracing finished with pending tiles");
        throw IllegalStateException("Parallel raytracing finished with pending tiles");
    }
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
