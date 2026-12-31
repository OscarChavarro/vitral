#include "java/lang/IllegalArgumentException.h"
#include "java/lang/IllegalStateException.h"
#include "java/lang/Runnable.h"
#include "java/lang/Runtime.h"
#include "java/lang/String.h"
#include "java/lang/Thread.h"
#include "java/lang/Throwable.h"
#include <cstdio>

#include "java/util/ArrayList.txx"
#include "java/util/concurrent/ConcurrentLinkedQueue.h"
#include "java/util/stream/IntStream.h"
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

ParallelRaytracer::ParallelRaytracer()
    : numberOfThreads(java::Runtime::getRuntime().availableProcessors()),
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

    java::Runnable consumerTask([&consumer]() { consumer.run(); });
    java::Thread consumerThread(&consumerTask);

    if ( reportProgress ) {
        printf("Starting parallel raytracing with %d threads.\n", numberOfThreads);
        producer.init(calculateTotalProgressElements(generatedTiles));
        progressReporterRef = &producer;
        consumerThread.start();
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

    // Each worker, with a raytracer of its own, takes tiles until there are none
    const java::IntConsumer renderTiles = [&](int worker) {
        RasterTileArea tile(resultingImageRef, 0, 0,
            resultingImageRef->getXSize(), resultingImageRef->getYSize());
        SimpleRaytracer raytracer(intersectorFactoryRef);
        raytracer.setShadowsEnabled(shadowsEnabled);
        raytracer.setReflectionEnabled(reflectionEnabled);
        raytracer.setRefractionEnabled(refractionEnabled);

        while ( pendingTiles.poll(&tile) ) {
            raytracer.execute(resultingImageRef,
                              rendererConfigurationRef,
                              sceneSnapshotRef,
                              progressReporterRef,
                              depthEncoderRef != 0 ? outDepthRef : 0,
                              depthEncoderRef,
                              tile.getStartX(),
                              tile.getStartY(),
                              tile.getEndX(),
                              tile.getEndY());
        }
        workerRayStatistics.get(worker) = raytracer.getRayStatistics();
        workerMarchingStatistics.get(worker) = raytracer.getMarchingStatistics();
    };

    bool failed = false;
    java::String failure;
    try {
        java::IntStream::range(0, numberOfThreads).parallel().forEach(renderTiles);
    }
    catch ( const java::Throwable& e ) {
        failed = true;
        failure = java::String("Parallel raytracing failed: ").concat(e.getMessage().c_str());
    }
    catch ( ... ) {
        failed = true;
        failure = "Parallel raytracing failed: unknown exception";
    }

    for ( int i = 0; i < numberOfThreads; i++ ) {
        rayStatistics.add(workerRayStatistics.get(i));
        marchingStatistics.add(workerMarchingStatistics.get(i));
    }

    if ( reportProgress ) {
        producer.finish();
        consumerThread.join();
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
