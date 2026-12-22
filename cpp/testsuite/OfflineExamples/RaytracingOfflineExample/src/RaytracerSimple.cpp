#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include <cstdio>
#include <cstdlib>

#include "java/util/ArrayList.txx"
#include "RaytracingOfflineOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsole.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
static const char* SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
static const int ELAPSED_TIME_DECIMALS = 3;
static const int EXIT_CODE_READ_ERROR = -1;
static const int EXIT_CODE_IMAGE_ERROR = 1;

static void printRayStatistics(const RenderRayStatistics& statistics)
{
    printf("Ray statistics:\n");
    printf("  Nearest-hit rays: %12lld\n", statistics.getRays());
    printf("  Shadow rays:      %12lld\n", statistics.getShadowRays());
    printf("  Reflected rays:   %12lld\n", statistics.getReflectedRays());
    printf("  Refracted rays:   %12lld\n", statistics.getRefractedRays());
    printf("  Transmitted rays: %12lld\n", statistics.getTransmittedRays());
}

static void optimizeRendererConfigurationForScene(SimpleScene* scene, RendererConfiguration* rendererConfiguration)
{
    bool hasTextures = false;
    bool hasNormalMaps = false;
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();

    for (long int i = 0; i < bodies.size(); i++) {
        SimpleBody* body = bodies.get(i);
        if ( body->getTexture() != 0 ) hasTextures = true;
        if ( body->getNormalMap() != 0 ) hasNormalMaps = true;
        if ( hasTextures && hasNormalMaps ) break;
    }

    rendererConfiguration->setTexture(hasTextures);
    rendererConfiguration->setBumpMap(hasNormalMaps);
    // The default Gouraud selection shades without normal perturbation; the
    // Phong shaders apply the same per-pixel lighting plus the bump map.
    if ( hasNormalMaps ) {
        rendererConfiguration->setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    }
}

static void offlineExecution(const java::String& fileName,
                             bool save,
                             const java::String& outputFileName,
                             bool parallel,
                             TriangleMeshAccelerationMethod meshAccelerationMethod)
{
    SimpleScene scene;

    printf("Loading scene from %s: \n", fileName.c_str());

    try {
        ReaderMitScene readerMitScene;
        readerMitScene.importEnvironment(fileName.c_str(), &scene);
    }
    catch (const java::Exception& e) {
        fprintf(stderr, "Error reading %s: %s\n", fileName.c_str(), e.getMessage().c_str());
        fprintf(stderr, "There are scene samples on %s\n", SCENE_SAMPLES_PATH);
        std::exit(EXIT_CODE_READ_ERROR);
    }

    printf("Scene loaded OK!\n");

    RGBImageUncompressed resultingImage;
    Camera* activeCamera = scene.getActiveCamera();
    if ( !resultingImage.initNoFill((int)activeCamera->getViewportXSize(),
                                    (int)activeCamera->getViewportYSize()) ) {
        fprintf(stderr, "Error creating image!\n");
        std::exit(EXIT_CODE_IMAGE_ERROR);
    }

    ProgressMonitorConsole reporter;
    RendererConfiguration rendererConfiguration;
    optimizeRendererConfigurationForScene(&scene, &rendererConfiguration);
    rendererConfiguration.setMeshAccelerationMethod(meshAccelerationMethod);

    SimpleRaytracer visualizationEngine;
    CameraSnapshot* cameraSnapshot =
        activeCamera->exportToCameraSnapshot(resultingImage.getXSize(), resultingImage.getYSize());
    SimpleSceneSnapshot* sceneSnapshot =
        scene.exportToSimpleSceneSnapshot(cameraSnapshot, scene.getActiveBackground());

    // Acceleration structures are built here so their time is reported
    // apart; the raytracers find them built and do not rebuild them.
    StopWatch buildClock;
    buildClock.start();
    SimpleRaytracer::prepareAccelerationStructures(sceneSnapshot->getSimpleBodies(),
        &rendererConfiguration);
    buildClock.stop();
    printf("Mesh acceleration \"%s\" prepared in %s seconds.\n",
        TriangleMeshAccelerationMethodUtil::name(meshAccelerationMethod),
        VSDK::formatDouble(buildClock.getElapsedRealTime(), ELAPSED_TIME_DECIMALS).c_str());

    StopWatch clock;
    RenderRayStatistics rayStatistics;

    clock.start();
    if ( parallel ) {
        ParallelRaytracer parallelRaytracer;
        parallelRaytracer.execute(&resultingImage,
                                  &rendererConfiguration,
                                  sceneSnapshot,
                                  true);
        rayStatistics = parallelRaytracer.getRayStatistics();
        parallelRaytracer.dispose();
    }
    else {
        visualizationEngine.execute(&resultingImage,
                                    &rendererConfiguration,
                                    sceneSnapshot,
                                    &reporter,
                                    (ZBuffer*)0);
        rayStatistics = visualizationEngine.getRayStatistics();
    }
    clock.stop();

    printf("Image generated in %s seconds.\n",
        VSDK::formatDouble(clock.getElapsedRealTime(), ELAPSED_TIME_DECIMALS).c_str());
    if ( RaytraceStatistics::isEnabled() ) {
        RaytraceStatistics::printSummary();
    }

    if ( save ) {
        ImageExporter imageExporter;
        if ( !imageExporter.exportImage(outputFileName, &resultingImage) ) {
            fprintf(stderr, "Error saving output image!\n");
            std::exit(EXIT_CODE_IMAGE_ERROR);
        }
    }

    delete sceneSnapshot;
    printRayStatistics(rayStatistics);
}

int main(int argc, char** argv)
{
    java::ArrayList<java::String> args;
    for (int i = 1; i < argc; i++) {
        args.add(argv[i]);
    }

    RaytracingOfflineOptions options;
    CommandLineParser parser("RaytracingOfflineExample", "[options] [SCENE.ray]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(args);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, result, &exitCode) ) {
        return exitCode;
    }
    options.takeOperands(result);

    if ( options.shouldPrintStatistics() ) {
        RaytraceStatistics::setEnabled(true);
    }
    offlineExecution(options.getSceneFile(),
                     options.shouldSave(),
                     options.getOutputFile(),
                     options.shouldUseParallelExecutor(),
                     options.getMeshAccelerationMethod());
    return 0;
}
