#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#ifdef VITRAL_WITH_POSIX_THREADS
#include <unistd.h>
#endif
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/io/geometry/mit/ReaderMitScene.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/raytracing/ParallelRaytracer.h"
#include "vsdk/toolkit/render/raytracing/SimpleRaytracer.h"

// Turbo C++ counterpart of
// cpp/base/src/test/vsdk/toolkit/render/raytracing/ParallelRaytracerStressTest.cpp
// (Java's `vsdk.toolkit.render.raytracing.ParallelRaytracerStressTest`):
// concurrency gate of phase P6 (doc/typeScriptSharedMemoryAllocationPlan.md
// of RenderPark). One prepared snapshot traced by 1, 2, N and 4 N threads (N
// processors) gives the image of the serial raytracer (AE = 0), for the
// triangle meshes of a `RaytracingOfflineExample` scene and for the same
// meshes in a `TriangleMeshGroup`, under BVH and grid acceleration.

static const int WIDTH = 64;
static const int HEIGHT = 48;

static void readScene(const char* sceneName, SimpleScene* scene)
{
    ReaderMitScene reader;
    String path(VITRAL_REPOSITORY_ROOT "/etc/geometry/mitscenes/");
    path = path + sceneName;
    reader.importEnvironment(path.c_str(), scene);
}

/**
The meshes of the scene as one `TriangleMeshGroup` body, placed and shaded as
the first mesh body. Java builds a new scene with the camera, background and
lights of this one; here the scene owns its elements, so the first mesh body
takes the group and the other bodies are removed, which leaves the same
scene.
*/
static void groupMeshes(SimpleScene* scene)
{
    long int i;
    ArrayList<SimpleBody*>& bodies = scene->getSimpleBodies();
    ArrayList<TriangleMesh> meshes;
    SimpleBody* firstMeshBody = NULL;

    for ( i = 0; i < bodies.size(); i++ ) {
        TriangleMesh* mesh = vitralTestCast(bodies.get(i)->getGeometry(), TriangleMesh::CLASS, (TriangleMesh*)0);
        if ( mesh != NULL ) {
            meshes.add(*mesh);
            if ( firstMeshBody == NULL ) {
                firstMeshBody = bodies.get(i);
            }
        }
    }
    firstMeshBody->setGeometry(new TriangleMeshGroup(meshes));
    for ( i = bodies.size() - 1; i >= 0; i-- ) {
        if ( bodies.get(i) != firstMeshBody ) {
            delete bodies.get(i);
            bodies.remove(i);
        }
    }
}

static BOOLEAN samePixel(const RGBPixel& a, const RGBPixel& b)
{
    return a.getR() == b.getR() && a.getG() == b.getG() && a.getB() == b.getB();
}

static int countDifferentPixels(const RGBImageUncompressed& expected,
    const RGBImageUncompressed& actual)
{
    int x;
    int y;
    int differentPixels = 0;
    RGBPixel a;
    RGBPixel b;
    for ( y = 0; y < HEIGHT; y++ ) {
        for ( x = 0; x < WIDTH; x++ ) {
            expected.getPixelRgb(x, y, &a);
            actual.getPixelRgb(x, y, &b);
            if ( !samePixel(a, b) ) {
                differentPixels++;
            }
        }
    }
    return differentPixels;
}

static int countObjectPixels(const RGBImageUncompressed& image)
{
    int x;
    int y;
    int objectPixels = 0;
    RGBPixel backgroundPixel;
    RGBPixel p;
    image.getPixelRgb(0, 0, &backgroundPixel);
    for ( y = 0; y < HEIGHT; y++ ) {
        for ( x = 0; x < WIDTH; x++ ) {
            image.getPixelRgb(x, y, &p);
            if ( !samePixel(p, backgroundPixel) ) {
                objectPixels++;
            }
        }
    }
    return objectPixels;
}

/**
Traces the prepared snapshot of the scene serially and then with each thread
count (twice per raytracer, as threads are reused between images)
@return the number of pixels that differ from the serial image, summed over
the thread counts; -1 if the serial image shows no object
*/
static int raytraceAtThreadCounts(SimpleScene* scene,
    TriangleMeshAccelerationMethod::Value method)
{
    int i;
    int pass;
#ifdef VITRAL_WITH_POSIX_THREADS
    const int processors = (int)sysconf(_SC_NPROCESSORS_ONLN);
#else
    const int processors = 1;
#endif
    int threadCounts[4];
    SimpleSceneSnapshot* snapshot = scene->exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
    RendererConfiguration quality;
    RGBImageUncompressed serialImage;
    int differentPixels = 0;

    threadCounts[0] = 1;
    threadCounts[1] = 2;
    threadCounts[2] = processors;
    threadCounts[3] = 4 * processors;
    quality.setMeshAccelerationMethod(method);
    SimpleRaytracer::prepareAccelerationStructures(
        snapshot->getSimpleBodies(), &quality);
    serialImage.init(WIDTH, HEIGHT);
    SimpleRaytracer serialRaytracer;
    serialRaytracer.execute(&serialImage, &quality, snapshot, 0);
    if ( countObjectPixels(serialImage) <= 100 ) {
        delete snapshot;
        return -1;
    }
    for ( i = 0; i < 4; i++ ) {
        ParallelRaytracer parallelRaytracer(threadCounts[i]);
        for ( pass = 0; pass < 2; pass++ ) {
            RGBImageUncompressed parallelImage;
            parallelImage.init(WIDTH, HEIGHT);
            parallelRaytracer.execute(&parallelImage, &quality, snapshot, FALSE);
            differentPixels += countDifferentPixels(serialImage, parallelImage);
        }
        parallelRaytracer.dispose();
    }
    delete snapshot;
    return differentPixels;
}

TEST(ParallelRaytracerStressTest, given_meshScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing) {
    // 1. Arrange
    SimpleScene scene;
    readScene("cow.ray", &scene);

    // Action
    int differentPixels = raytraceAtThreadCounts(
        &scene, TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    // Assert
    EXPECT_EQ(differentPixels, 0);
}

TEST(ParallelRaytracerStressTest, given_meshScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing) {
    // 1. Arrange
    SimpleScene scene;
    readScene("cow.ray", &scene);

    // Action
    int differentPixels = raytraceAtThreadCounts(
        &scene, TriangleMeshAccelerationMethod::VOXEL_GRID);

    // Assert
    EXPECT_EQ(differentPixels, 0);
}

TEST(ParallelRaytracerStressTest, given_meshGroupScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing) {
    // 1. Arrange
    SimpleScene scene;
    readScene("cow.ray", &scene);
    groupMeshes(&scene);

    // Action
    int differentPixels = raytraceAtThreadCounts(
        &scene, TriangleMeshAccelerationMethod::WALD2007_BINNED_SAH);

    // Assert
    EXPECT_EQ(differentPixels, 0);
}

TEST(ParallelRaytracerStressTest, given_meshGroupScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing) {
    // 1. Arrange
    SimpleScene scene;
    readScene("cow.ray", &scene);
    groupMeshes(&scene);

    // Action
    int differentPixels = raytraceAtThreadCounts(
        &scene, TriangleMeshAccelerationMethod::VOXEL_GRID);

    // Assert
    EXPECT_EQ(differentPixels, 0);
}

VITRAL_TEST_MAIN()
