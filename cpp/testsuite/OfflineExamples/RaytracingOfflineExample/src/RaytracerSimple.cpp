#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include "java/lang/Runtime.h"
#include <cstdio>
#include <cstdlib>

#include "java/util/ArrayList.txx"
#include "RaytracingOfflineOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsole.h"
#include "java/io/File.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/render/raymarching/ParallelRaymarcher.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersector.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
static const char* SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
static const int ELAPSED_TIME_DECIMALS = 3;
static const int EXIT_CODE_READ_ERROR = -1;
static const int EXIT_CODE_IMAGE_ERROR = 1;
static const int EXIT_CODE_REFERENCE_MISMATCH = 2;

/**
Compares `image` with the image of `referenceFileName`, pixel by pixel.
@return true when both have the same size and the same pixels
*/
static bool matchesReference(RGBImageUncompressed* image, const java::String& referenceFileName)
{
    RGBImageUncompressed* reference = 0;
    try {
        reference = ImagePersistence::importRGB(java::File(referenceFileName));
    }
    catch (const java::Exception& e) {
        fprintf(stderr, "Error reading the reference %s: %s\n", referenceFileName.c_str(),
            e.getMessage().c_str());
        std::exit(EXIT_CODE_IMAGE_ERROR);
    }
    if ( reference == 0 ) {
        fprintf(stderr, "Error reading the reference %s\n", referenceFileName.c_str());
        std::exit(EXIT_CODE_IMAGE_ERROR);
    }
    if ( reference->getXSize() != image->getXSize() || reference->getYSize() != image->getYSize() ) {
        printf("Reference %s: size %dx%d, the image is %dx%d\n", referenceFileName.c_str(),
            reference->getXSize(), reference->getYSize(), image->getXSize(), image->getYSize());
        delete reference;
        return false;
    }
    long long differentPixels = 0;
    int maximumDifference = 0;
    RGBPixel expected;
    RGBPixel actual;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            reference->getPixelRgb(x, y, &expected);
            image->getPixelRgb(x, y, &actual);
            int differences[3] = {
                (int)(unsigned char)expected.getR() - (int)(unsigned char)actual.getR(),
                (int)(unsigned char)expected.getG() - (int)(unsigned char)actual.getG(),
                (int)(unsigned char)expected.getB() - (int)(unsigned char)actual.getB()
            };
            bool different = false;
            for ( int i = 0; i < 3; i++ ) {
                int difference = differences[i] < 0 ? -differences[i] : differences[i];
                if ( difference > 0 ) different = true;
                if ( difference > maximumDifference ) maximumDifference = difference;
            }
            if ( different ) differentPixels++;
        }
    }
    delete reference;
    printf("Reference %s: %lld of %lld pixels differ (maximum channel difference %d)\n",
        referenceFileName.c_str(), differentPixels, (long long)image->getXSize() * image->getYSize(),
        maximumDifference);
    return differentPixels == 0;
}

static void printRayStatistics(const RenderRayStatistics& statistics)
{
    printf("Ray statistics:\n");
    printf("  Nearest-hit rays: %12lld\n", statistics.getRays());
    printf("  Shadow rays:      %12lld\n", statistics.getShadowRays());
    printf("  Reflected rays:   %12lld\n", statistics.getReflectedRays());
    printf("  Refracted rays:   %12lld\n", statistics.getRefractedRays());
    printf("  Transmitted rays: %12lld\n", statistics.getTransmittedRays());
}

static void printMarchingStatistics(const RaymarchingStatistics& statistics)
{
    const double rays = statistics.getRays() > 0 ? (double)statistics.getRays() : 1.0;
    printf("Raymarching statistics:\n");
    printf("  Steps:                %14lld (%.1f per ray)\n", statistics.getSteps(), statistics.getSteps() / rays);
    printf("  Distance evaluations: %14lld (%.1f per ray)\n", statistics.getDistanceEvaluations(),
        statistics.getDistanceEvaluations() / rays);
    printf("  Rays at step limit:   %14lld\n", statistics.getRaysAtStepLimit());
}

static void printBodiesNotDrawn(SimpleScene* scene)
{
    java::ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    for ( long int i = 0; i < bodies.size(); i++ ) {
        if ( !RaymarchingIntersector::canMarch(*bodies.get(i)) ) {
            printf("Not drawn, it has no signed distance: body %ld \"%s\"\n", i, bodies.get(i)->getName().c_str());
        }
    }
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
                             int threads,
                             bool shadows,
                             bool reflection,
                             bool refraction,
                             bool raymarching,
                             const RaymarchingConfiguration& raymarchingConfiguration,
                             TriangleMeshAccelerationMethod meshAccelerationMethod,
                             int indirectIlluminationModels,
                             const java::String& referenceFileName)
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
    rendererConfiguration.setIndirectIlluminationModels(indirectIlluminationModels);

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

    RaymarchingStatistics marchingStatistics;
    if ( raymarching ) {
        SimpleRaymarcher::prepareSignedDistances(scene.getSimpleBodies(), raymarchingConfiguration);
        printBodiesNotDrawn(&scene);
    }

    clock.start();
    if ( raymarching && parallel ) {
        ParallelRaymarcher raymarcher(threads);
        raymarcher.setConfiguration(raymarchingConfiguration);
        raymarcher.setShadowsEnabled(shadows);
        raymarcher.setReflectionEnabled(reflection);
        raymarcher.setRefractionEnabled(refraction);
        raymarcher.execute(&resultingImage, &rendererConfiguration, sceneSnapshot, true);
        rayStatistics = raymarcher.getRayStatistics();
        marchingStatistics = raymarcher.getMarchingStatistics();
    }
    else if ( raymarching ) {
        SimpleRaymarcher raymarcher(raymarchingConfiguration);
        raymarcher.setShadowsEnabled(shadows);
        raymarcher.setReflectionEnabled(reflection);
        raymarcher.setRefractionEnabled(refraction);
        raymarcher.execute(&resultingImage, &rendererConfiguration, sceneSnapshot, &reporter);
        rayStatistics = raymarcher.getRayStatistics();
        marchingStatistics = raymarcher.getMarchingStatistics();
    }
    else if ( parallel ) {
        ParallelRaytracer parallelRaytracer(threads);
        parallelRaytracer.setShadowsEnabled(shadows);
        parallelRaytracer.setReflectionEnabled(reflection);
        parallelRaytracer.setRefractionEnabled(refraction);
        parallelRaytracer.execute(&resultingImage,
                                  &rendererConfiguration,
                                  sceneSnapshot,
                                  true);
        rayStatistics = parallelRaytracer.getRayStatistics();
        parallelRaytracer.dispose();
    }
    else {
        visualizationEngine.setShadowsEnabled(shadows);
        visualizationEngine.setReflectionEnabled(reflection);
        visualizationEngine.setRefractionEnabled(refraction);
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
    if ( raymarching ) {
        printMarchingStatistics(marchingStatistics);
    }

    if ( !referenceFileName.isEmpty() && !matchesReference(&resultingImage, referenceFileName) ) {
        std::exit(EXIT_CODE_REFERENCE_MISMATCH);
    }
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
                     options.getThreadCount() > 0 ? options.getThreadCount() :
                         java::Runtime::getRuntime().availableProcessors(),
                     options.shouldTraceShadows(),
                     options.shouldTraceReflection(),
                     options.shouldTraceRefraction(),
                     options.shouldRaymarch(),
                     options.getRaymarchingConfiguration(),
                     options.getMeshAccelerationMethod(),
                     options.getIndirectIlluminationModels(),
                     options.getReferenceFile());
    return 0;
}
