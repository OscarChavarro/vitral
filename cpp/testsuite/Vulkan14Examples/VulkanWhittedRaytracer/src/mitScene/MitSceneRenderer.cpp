#include <cstdio>

#include "java/io/File.h"
#include "java/lang/Exception.h"
#include "java/util/ArrayList.txx"

#include "io/ImageExporter.h"
#include "mitScene/ImageDifference.h"
#include "mitScene/MitSceneRenderer.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/processing/StopWatch.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

MitSceneRenderer::MitSceneRenderer() : doublePrecision(false), polygonal(false), timingFrames(1)
{
}

bool
MitSceneRenderer::init(bool isRayTracingWanted)
{
    // From the folder of the program, or from the one of its executable
    session.getSpirvReader().addSearchPath("../../../vulkan14/build/etc/spir-v");
    session.getSpirvReader().addSearchPath("../../../../vulkan14/build/etc/spir-v");
    if (!session.init(isRayTracingWanted)) {
        fprintf(stderr, "No Vulkan 1.4 device can render scenes\n");
        return false;
    }
    printf("Device: %s, method %s\n", session.getDeviceName().c_str(),
        session.isRayTracingEnabled() ? "rtx" : "gpu-compute");
    return true;
}

void
MitSceneRenderer::setDoublePrecision(bool value)
{
    doublePrecision = value;
}

void
MitSceneRenderer::setPolygonal(bool value)
{
    polygonal = value;
}

void
MitSceneRenderer::setTimingFrames(int value)
{
    timingFrames = value > 0 ? value : 1;
}

void
MitSceneRenderer::destroy()
{
    session.destroy();
}

/** Textures and normal maps when the scene has them */
void
MitSceneRenderer::configure(SimpleScene &scene, RendererConfiguration &outConfiguration)
{
    bool hasTextures = false;
    bool hasNormalMaps = false;
    const java::ArrayList<SimpleBody *> &bodies = scene.getSimpleBodies();
    for (long int i = 0; i < bodies.size(); i++) {
        hasTextures = hasTextures || bodies.get(i)->getTexture() != nullptr;
        hasNormalMaps = hasNormalMaps || bodies.get(i)->getNormalMap() != nullptr;
    }
    outConfiguration.setTexture(hasTextures);
    outConfiguration.setBumpMap(hasNormalMaps);
    if (hasNormalMaps) {
        outConfiguration.setShadingType(RendererConfiguration::SHADING_TYPE_PHONG);
    }
}

java::String
MitSceneRenderer::baseName(const java::String &fileName)
{
    const java::String name = java::File(fileName).getName();
    const int dot = static_cast<int>(name.lastIndexOf('.'));
    return dot > 0 ? name.substring(0, dot) : name;
}

bool
MitSceneRenderer::compare(const java::String &name, const java::String &directory,
    const RendererConfiguration &configuration, SimpleSceneSnapshot &snapshot,
    RGBImageUncompressed &image)
{
    RGBImageUncompressed expected;
    expected.init(image.getXSize(), image.getYSize());
    SimpleRaytracer::prepareAccelerationStructures(snapshot.getSimpleBodies(), &configuration);
    ParallelRaytracer raytracer;
    double cpuTime = 0.0;
    for (int i = 0; i < timingFrames; i++) {
        StopWatch watch;
        watch.start();
        raytracer.execute(&expected, &configuration, &snapshot, false);
        const double time = watch.getElapsedRealTime();
        cpuTime = i == 0 || time < cpuTime ? time : cpuTime;
    }
    raytracer.dispose();

    const ImageDifference difference(expected, image);
    printf("%s: maximum %d, mean %.4f, RMSE %.4f, PSNR %.1f dB, over 1: %.4f %%, over 8: %.4f %%, "
           "CPU %.4f s\n",
        name.c_str(), difference.getMaximum(), difference.getMeanAbsolute(),
        difference.getRootMeanSquare(), difference.getPeakSignalToNoiseRatio(),
        100.0 * difference.getFractionOver1(), 100.0 * difference.getFractionOver8(), cpuTime);

    RGBImageUncompressed differenceImage;
    ImageDifference::createImage(expected, image, differenceImage);
    const java::String prefix = directory + "/" + name;
    return ImageExporter::exportImage(prefix + "-gpu.png", &image) &&
        ImageExporter::exportImage(prefix + "-cpu.png", &expected) &&
        ImageExporter::exportImage(prefix + "-difference.png", &differenceImage);
}

bool
MitSceneRenderer::render(const java::String &sceneFile, const java::String &outputFile,
    const java::String &comparisonDirectory)
{
    const java::String name = baseName(sceneFile);
    SimpleScene scene;
    try {
        ReaderMitScene reader;
        reader.importEnvironment(sceneFile.c_str(), &scene);
    }
    catch (const java::Exception &e) {
        fprintf(stderr, "Error reading %s: %s\n", sceneFile.c_str(), e.getMessage().c_str());
        return false;
    }
    RendererConfiguration configuration;
    configure(scene, configuration);
    configuration.setUsePolygonalApproximationOnGpu(polygonal);
    Camera *camera = scene.getActiveCamera();
    RGBImageUncompressed image;
    if (!image.init(static_cast<int>(camera->getViewportXSize()),
            static_cast<int>(camera->getViewportYSize()))) {
        return false;
    }
    SimpleSceneSnapshot *snapshot = scene.exportToSimpleSceneSnapshot(
        camera->exportToCameraSnapshot(image.getXSize(), image.getYSize()),
        scene.getActiveBackground());

    VulkanSimpleRaytracer raytracer(session);
    raytracer.setDoublePrecision(doublePrecision);
    raytracer.setHardwareRayTracing(session.isRayTracingEnabled());
    bool ok = raytracer.setScene(*snapshot, configuration);
    if (!ok) {
        fprintf(stderr, "%s: not rendered\n", name.c_str());
        const java::ArrayList<java::String> missing = raytracer.getUnsupportedFeatures();
        for (long int i = 0; i < missing.size() && i < 5; i++) {
            fprintf(stderr, "    %s\n", missing.get(i).c_str());
        }
    }
    double time = 0.0;
    for (int i = 0; ok && i < timingFrames; i++) {
        ok = raytracer.execute(*snapshot->getCameraSnapshot(), image);
        time = i == 0 || raytracer.getTraceTime() < time ? raytracer.getTraceTime() : time;
    }
    if (ok) {
        printf("%s: %d x %d, preparation %.4f s, upload %.4f s, trace %.4f s\n", name.c_str(),
            image.getXSize(), image.getYSize(), raytracer.getPreparationTime(),
            raytracer.getUploadTime(), time);
        ok = comparisonDirectory.isEmpty() ? ImageExporter::exportImage(outputFile, &image) :
            compare(name, comparisonDirectory, configuration, *snapshot, image);
    }
    delete snapshot;
    fflush(stdout);
    return ok;
}
