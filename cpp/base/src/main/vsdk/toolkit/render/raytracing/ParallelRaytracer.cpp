#include "java/lang/Exception.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/String.h"
#include <cstdio>

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/Callable.h"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/Executors.h"
#include "java/util/concurrent/Future.h"
#include "java/lang/Void.h"
#include <pthread.h>
#include <unistd.h>
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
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

class ParallelRaytracerConsumerThreadData {
  private:
    /// BORROW: consumer of the `executeWithEncoder` call, which joins the thread before it ends.
    ParallelProgressMonitorConsumer* consumerRef;

  public:
    /// BORROW (return): the attribute `consumerRef`; never deleted by the caller.
    ParallelProgressMonitorConsumer* getConsumerRef() const { return consumerRef; }
    /// BORROW: `value`: kept in attribute `consumerRef`; never deleted here.
    void setConsumerRef(ParallelProgressMonitorConsumer* value) { consumerRef = value; }
};

class ParallelRaytracerTileWorker : public java::Callable<java::Void*> {
  private:
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    java::ConcurrentLinkedQueue<RasterTileArea>* pendingTilesRef;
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
    RenderRayStatistics* rayStatisticsRef; // This worker's slot, read after the join
    /// BORROW: owned by the caller of the parallel call, which waits for its workers; never deleted
    /// here.
    RaymarchingStatistics* marchingStatisticsRef; // As `rayStatisticsRef`
    /// BORROW: raytracer of the parallel call, which waits for its workers; never deleted here.
    const ParallelRaytracer* settingsRef;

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
    /// BORROW: `marchingStatisticsRef`: kept in attribute `marchingStatisticsRef` (see its owner);
    /// never deleted here.
    /// BORROW: `settingsRef`: kept in attribute `settingsRef` (see its owner); never deleted here.
    ParallelRaytracerTileWorker(java::ConcurrentLinkedQueue<RasterTileArea>* pendingTilesRef,
               RGBImageUncompressed* resultingImageRef,
               ZBuffer* depthBufferRef,
               const DepthBufferEncoder* depthEncoderRef,
               const RendererConfiguration* rendererConfigurationRef,
               SimpleSceneSnapshot* sceneSnapshotRef,
               ProgressMonitor* progressReporterRef,
               RenderRayStatistics* rayStatisticsRef,
               RaymarchingStatistics* marchingStatisticsRef,
               const ParallelRaytracer* settingsRef)
        : pendingTilesRef(pendingTilesRef),
          resultingImageRef(resultingImageRef),
          depthBufferRef(depthBufferRef),
          depthEncoderRef(depthEncoderRef),
          rendererConfigurationRef(rendererConfigurationRef),
          sceneSnapshotRef(sceneSnapshotRef),
          progressReporterRef(progressReporterRef),
          rayStatisticsRef(rayStatisticsRef),
          marchingStatisticsRef(marchingStatisticsRef),
          settingsRef(settingsRef)
    {
    }

    /// OWN (return): null, or a new object; the caller of `Future::get` deletes it.
    virtual java::Void* call() override
    {
        RasterTileArea tile(resultingImageRef, 0, 0,
            resultingImageRef->getXSize(), resultingImageRef->getYSize());
        SimpleRaytracer raytracer(settingsRef->getIntersectorFactory());
        raytracer.setShadowsEnabled(settingsRef->areShadowsEnabled());
        raytracer.setReflectionEnabled(settingsRef->isReflectionEnabled());
        raytracer.setRefractionEnabled(settingsRef->isRefractionEnabled());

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
        *rayStatisticsRef = raytracer.getRayStatistics();
        *marchingStatisticsRef = raytracer.getMarchingStatistics();
        return nullptr;
    }
};

ParallelRaytracer::ParallelRaytracer()
    : numberOfThreads(availableProcessors()),
      executorService(0),
      depthBufferMode(DepthBufferMode::NONE),
      openGlDepthRangeNear(0.0),
      openGlDepthRangeFar(1.0),
      depthBuffer(0),
      rayStatistics(),
      marchingStatistics(),
      intersectorFactoryRef(0),
      shadowsEnabled(true),
      reflectionEnabled(true),
      refractionEnabled(true)
{
}

ParallelRaytracer::ParallelRaytracer(int numberOfThreads)
    : numberOfThreads(numberOfThreads),
      executorService(0),
      depthBufferMode(DepthBufferMode::NONE),
      openGlDepthRangeNear(0.0),
      openGlDepthRangeFar(1.0),
      depthBuffer(0),
      rayStatistics(),
      marchingStatistics(),
      intersectorFactoryRef(0),
      shadowsEnabled(true),
      reflectionEnabled(true),
      refractionEnabled(true)
{
    if ( numberOfThreads <= 0 ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "ParallelRaytracer",
            "numberOfThreads must be > 0");
        throw java::IllegalArgumentException("numberOfThreads must be > 0");
    }
}

ParallelRaytracer::~ParallelRaytracer()
{
    dispose();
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

int ParallelRaytracer::availableProcessors()
{
#ifdef VITRAL_WITH_POSIX_THREADS
    long cpuCount = sysconf(_SC_NPROCESSORS_ONLN);
    return cpuCount > 0 ? (int)cpuCount : 1;
#else
    // Without POSIX threads the pool runs each task in the caller
    return 1;
#endif
}

int ParallelRaytracer::getNumberOfThreads() const
{
    return numberOfThreads;
}

const RenderRayStatistics& ParallelRaytracer::getRayStatistics() const
{
    return rayStatistics;
}

const RaymarchingStatistics& ParallelRaytracer::getMarchingStatistics() const
{
    return marchingStatistics;
}

void ParallelRaytracer::setIntersectorFactory(const SceneIntersectorFactory* newIntersectorFactoryRef)
{
    intersectorFactoryRef = newIntersectorFactoryRef;
}

const SceneIntersectorFactory* ParallelRaytracer::getIntersectorFactory() const
{
    return intersectorFactoryRef;
}

void ParallelRaytracer::setShadowsEnabled(bool enabled)
{
    shadowsEnabled = enabled;
}

bool ParallelRaytracer::areShadowsEnabled() const
{
    return shadowsEnabled;
}

void ParallelRaytracer::setReflectionEnabled(bool enabled)
{
    reflectionEnabled = enabled;
}

bool ParallelRaytracer::isReflectionEnabled() const
{
    return reflectionEnabled;
}

void ParallelRaytracer::setRefractionEnabled(bool enabled)
{
    refractionEnabled = enabled;
}

bool ParallelRaytracer::isRefractionEnabled() const
{
    return refractionEnabled;
}

java::ExecutorService* ParallelRaytracer::getExecutorService()
{
    if ( executorService == 0 ) {
        executorService = java::Executors::newFixedThreadPool(numberOfThreads);
    }
    return executorService;
}

void* ParallelRaytracer::progressConsumerMain(void* argRef)
{
    /// BORROW: parameter `argRef`; valid in this function; never deleted here.
    ParallelRaytracerConsumerThreadData* dataRef =
        reinterpret_cast<ParallelRaytracerConsumerThreadData*>(argRef);
    dataRef->getConsumerRef()->run();
    return 0;
}

long long ParallelRaytracer::calculateTotalProgressElements(
    const java::ArrayList<RasterTileArea>& generatedTiles)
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
    bool reportProgress)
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
    bool reportProgress)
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
        throw java::IllegalArgumentException("Depth buffer size must match the image size");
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
    bool reportProgress)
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
    java::ArrayList<RasterTileArea> generatedTiles = tileGenerator.getTiles();
    java::ConcurrentLinkedQueue<RasterTileArea> pendingTiles(generatedTiles);

    java::ConcurrentLinkedQueue<ParallelProgressMonitorEvent> progressEvents;
    ParallelProgressMonitorProducer producer(&progressEvents);
    ParallelProgressMonitorConsumer consumer(&progressEvents);
    /// BORROW: `producer`; valid in this function; never deleted here.
    ProgressMonitor* progressReporterRef = 0;

#ifdef VITRAL_WITH_POSIX_THREADS
    pthread_t consumerThread;
    ParallelRaytracerConsumerThreadData consumerData;
    consumerData.setConsumerRef(&consumer);
#endif

    if ( reportProgress ) {
        printf("Starting parallel raytracing with %d threads.\n", numberOfThreads);
        producer.init(calculateTotalProgressElements(generatedTiles));
        progressReporterRef = &producer;
#ifdef VITRAL_WITH_POSIX_THREADS
        pthread_create(&consumerThread, 0, &progressConsumerMain, &consumerData);
#endif
    }

    // Built here, before the workers start: their own calls only read.
    RaytraceStatistics::isEnabled(); // Its first call decides the answer
    SimpleRaytracer::prepareAccelerationStructures(
        sceneSnapshotRef->getSimpleBodies(), rendererConfigurationRef);
    sceneSnapshotRef->prepare();

    rayStatistics.clear();
    marchingStatistics.clear();
    java::ArrayList<RenderRayStatistics> workerRayStatistics;
    java::ArrayList<RaymarchingStatistics> workerMarchingStatistics;
    for ( int i = 0; i < numberOfThreads; i++ ) {
        workerRayStatistics.add(RenderRayStatistics());
        workerMarchingStatistics.add(RaymarchingStatistics());
    }

    java::ArrayList<java::Future<java::Void*> > futures;
    for ( int i = 0; i < numberOfThreads; i++ ) {
        futures.add(getExecutorService()->submit(new ParallelRaytracerTileWorker(
            &pendingTiles,
            resultingImageRef,
            depthEncoderRef != 0 ? outDepthRef : 0,
            depthEncoderRef,
            rendererConfigurationRef,
            sceneSnapshotRef,
            progressReporterRef,
            &workerRayStatistics.get(i),
            &workerMarchingStatistics.get(i),
            this)));
    }

    bool failed = false;
    java::String failure;
    for ( long int i = 0; i < futures.size(); i++ ) {
        try {
            futures.get(i).get();
        }
        catch ( const java::Exception& e ) {
            if ( !failed ) {
                failed = true;
                failure = java::String("Parallel raytracing failed: ").concat(e.getMessage().c_str());
            }
        }
    }

    for ( int i = 0; i < numberOfThreads; i++ ) {
        rayStatistics.add(workerRayStatistics.get(i));
        marchingStatistics.add(workerMarchingStatistics.get(i));
    }

    if ( reportProgress ) {
        producer.finish();
#ifdef VITRAL_WITH_POSIX_THREADS
        pthread_join(consumerThread, 0);
#else
        consumer.run();
#endif
    }

    if ( failed ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "execute", failure.c_str());
        throw java::IllegalStateException(failure);
    }
    if ( !pendingTiles.isEmpty() ) {
        Logger::reportMessage("ParallelRaytracer", Logger::ERROR, "execute",
            "Parallel raytracing finished with pending tiles");
        throw java::IllegalStateException("Parallel raytracing finished with pending tiles");
    }
}

void ParallelRaytracer::dispose()
{
    if ( executorService != 0 ) {
        executorService->shutdownNow();
        delete executorService;
        executorService = 0;
    }
}
