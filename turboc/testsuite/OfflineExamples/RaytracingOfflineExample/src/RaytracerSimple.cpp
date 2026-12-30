#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "java/util/ArrayList.txx"
#include "RaytracingOfflineOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "ImageExporter.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/statistics/RaytraceStatistics.h"
#include "vsdk/toolkit/mathCore/statistics/RenderRayStatistics.h"
#ifndef __TURBOC__
#include "vsdk/toolkit/gui/feedback/ProgressMonitorConsole.h"
#endif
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
#ifndef __TURBOC__
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#endif
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "java/lang/Exception.h"
#ifdef TURBO_C_286_ENABLED
#include "svgalib/Protected286ProgressMonitor.h"
#endif
static const char* SCENE_SAMPLES_PATH = "../../../../etc/geometry/mitscenes/";
static const int ELAPSED_TIME_DECIMALS = 3;
static const int EXIT_CODE_READ_ERROR = -1;
static const int EXIT_CODE_IMAGE_ERROR = 1;
static const int EXIT_CODE_REFERENCE_MISMATCH = 2;

#ifdef __TURBOC__
// C0L's implicit stack in the manually linked DOS executable is only 272
// bytes. ReaderMitScene alone needs more than 1.5 KiB in automatic buffers;
// make the runtime reserve enough conventional memory for this program.
unsigned _stklen = 32768U;
#endif

/**
Compares `image` with the image of `referenceFileName`, pixel by pixel.
@return true when both have the same size and the same pixels

Turbo C++ port note: `ImagePersistence::importRGB` throws no exception here,
it gives an empty image when the file cannot be read (i.e. a .png without
WITH_PNG), which is reported as a read error.
*/
static BOOLEAN matchesReference(RGBImageUncompressed* image, const String& referenceFileName)
{
    File referenceFile(referenceFileName);
    RGBImageUncompressed* reference = ImagePersistence::importRGB(referenceFile);
    if ( reference == 0 || reference->getXSize() <= 0 || reference->getYSize() <= 0 ) {
        fprintf(stderr, "Error reading the reference %s\n", referenceFileName.c_str());
        exit(EXIT_CODE_IMAGE_ERROR);
    }
    if ( reference->getXSize() != image->getXSize() || reference->getYSize() != image->getYSize() ) {
        printf("Reference %s: size %dx%d, the image is %dx%d\n", referenceFileName.c_str(),
            reference->getXSize(), reference->getYSize(), image->getXSize(), image->getYSize());
        delete reference;
        return FALSE;
    }
    // A long, not the long long of the cpp port: Turbo C++ 3.0 has no 64-bit
    // integer, and the 32 bits of its long hold the pixels of any image
    long differentPixels = 0;
    int maximumDifference = 0;
    RGBPixel expected;
    RGBPixel actual;
    for ( int y = 0; y < image->getYSize(); y++ ) {
        for ( int x = 0; x < image->getXSize(); x++ ) {
            reference->getPixelRgb(x, y, &expected);
            image->getPixelRgb(x, y, &actual);
            int differences[3];
            differences[0] = (int)(unsigned char)expected.getR() - (int)(unsigned char)actual.getR();
            differences[1] = (int)(unsigned char)expected.getG() - (int)(unsigned char)actual.getG();
            differences[2] = (int)(unsigned char)expected.getB() - (int)(unsigned char)actual.getB();
            BOOLEAN different = FALSE;
            for ( int i = 0; i < 3; i++ ) {
                int difference = differences[i] < 0 ? -differences[i] : differences[i];
                if ( difference > 0 ) different = TRUE;
                if ( difference > maximumDifference ) maximumDifference = difference;
            }
            if ( different ) differentPixels++;
        }
    }
    delete reference;
    printf("Reference %s: %ld of %ld pixels differ (maximum channel difference %d)\n",
        referenceFileName.c_str(), differentPixels, (long)image->getXSize() * (long)image->getYSize(),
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

static void optimizeRendererConfigurationForScene(SimpleScene* scene, RendererConfiguration* rendererConfiguration)
{
    BOOLEAN hasTextures = FALSE;
    BOOLEAN hasNormalMaps = FALSE;
    ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();

    for (long int i = 0; i < bodies.size(); i++) {
        SimpleBody* body = bodies.get(i);
        if ( body->getTexture() != 0 ) hasTextures = TRUE;
        if ( body->getNormalMap() != 0 ) hasNormalMaps = TRUE;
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

// Changes the camera viewport keeping the horizontal field of view of the
// scene, so a different aspect ratio does not stretch the image
static void resizeCameraViewport(Camera* camera, int xSize, int ySize)
{
    double oldAspect = camera->getViewportXSize() / camera->getViewportYSize();
    double newAspect = ((double)xSize) / ((double)ySize);
    double verticalHalfAngle = camera->getFov() * M_PI / 360.0;
    double horizontalHalfAngle = atan(tan(verticalHalfAngle) * oldAspect);
    verticalHalfAngle = atan(tan(horizontalHalfAngle) / newAspect);
    camera->setFov((verticalHalfAngle * 360.0) / M_PI);
    camera->updateViewportResize(xSize, ySize);
}

static void offlineExecution(const String& fileName,
                             BOOLEAN save,
                             const String& outputFileName,
                             BOOLEAN parallel,
                             int xResolution,
                             int yResolution,
                             TriangleMeshAccelerationMethod::Value meshAccelerationMethod,
                             int indirectIlluminationModels,
                             const String& referenceFileName)
{
    SimpleScene scene;

    printf("Loading scene from %s: \n", fileName.c_str());

    try {
        ReaderMitScene readerMitScene;
        readerMitScene.importEnvironment(fileName.c_str(), &scene);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (const Exception& e) {
        fprintf(stderr, "Error reading %s: %s\n", fileName.c_str(), e.getMessage().c_str());
        fprintf(stderr, "There are scene samples on %s\n", SCENE_SAMPLES_PATH);
        exit(EXIT_CODE_READ_ERROR);
    }
#endif

    printf("Scene loaded OK!\n");

    RGBImageUncompressed resultingImage;
    Camera* activeCamera = scene.getActiveCamera();
    if ( xResolution > 0 && yResolution > 0 ) {
        resizeCameraViewport(activeCamera, xResolution, yResolution);
    }
    if ( !resultingImage.initNoFill((int)activeCamera->getViewportXSize(),
                                    (int)activeCamera->getViewportYSize()) ) {
        fprintf(stderr, "Error creating image!\n");
        exit(EXIT_CODE_IMAGE_ERROR);
    }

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

    clock.start();
#ifdef __TURBOC__
    // DOS has one processor.  The protected monitor writes directly to VGA
    // text memory, so it remains observable after DOS services are unavailable.
    parallel = FALSE;
#ifdef TURBO_C_286_ENABLED
    Protected286ProgressMonitor reporter;
    visualizationEngine.execute(&resultingImage,
                                &rendererConfiguration,
                                sceneSnapshot,
                                &reporter,
                                (ZBuffer*)0);
#else
    visualizationEngine.execute(&resultingImage,
                                &rendererConfiguration,
                                sceneSnapshot,
                                (ProgressMonitor*)0,
                                (ZBuffer*)0);
#endif
    rayStatistics = visualizationEngine.getRayStatistics();
#else
    ProgressMonitorConsole reporter;
    if ( parallel ) {
        ParallelRaytracer parallelRaytracer;
        parallelRaytracer.execute(&resultingImage,
                                  &rendererConfiguration,
                                  sceneSnapshot,
                                  TRUE);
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
#endif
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
            exit(EXIT_CODE_IMAGE_ERROR);
        }
    }

    delete sceneSnapshot;
    printRayStatistics(rayStatistics);

    if ( !referenceFileName.isEmpty() && !matchesReference(&resultingImage, referenceFileName) ) {
        exit(EXIT_CODE_REFERENCE_MISMATCH);
    }
}

int main(int argc, char** argv)
{
    ArrayList<String> args;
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
        RaytraceStatistics::setEnabled(TRUE);
    }
    offlineExecution(options.getSceneFile(),
                     options.shouldSave(),
                     options.getOutputFile(),
                     options.shouldUseParallelExecutor(),
                     options.shouldUseSceneResolution() ? 0 : options.getXResolution(),
                     options.shouldUseSceneResolution() ? 0 : options.getYResolution(),
                     options.getMeshAccelerationMethod(),
                     options.getIndirectIlluminationModels(),
                     options.getReferenceFile());
    return 0;
}
