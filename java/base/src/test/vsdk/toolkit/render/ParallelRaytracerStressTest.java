package vsdk.toolkit.render;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.TriangleMeshAccelerationMethod;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.surface.TriangleMeshGroup;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.io.geometry.ReaderMitScene;
import vsdk.toolkit.media.RGBImageUncompressed;
import vsdk.toolkit.media.RGBPixel;
import vsdk.toolkit.render.raytracing.ParallelRaytracer;
import vsdk.toolkit.render.raytracing.SimpleRaytracer;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.vitralRepositoryRoot;

/**
Concurrency gate of phase P6 (doc/typeScriptSharedMemoryAllocationPlan.md
of RenderPark): one prepared snapshot traced by 1, 2, N and 4 N threads (N
processors; many more threads than cores shake out interleavings) gives the
image of the serial raytracer (AE = 0), for the triangle meshes of a
`RaytracingOfflineExample` scene and for the same meshes in a
`TriangleMeshGroup`, under BVH and grid acceleration.
*/
class ParallelRaytracerStressTest
{
    private static final String VITRAL_REPOSITORY_ROOT = vitralRepositoryRoot();
    private static final int WIDTH = 64;
    private static final int HEIGHT = 48;

    private static SimpleScene readScene(String sceneName) throws Exception
    {
        SimpleScene scene = new SimpleScene();
        ReaderMitScene reader = new ReaderMitScene();
        reader.importEnvironment(
            VITRAL_REPOSITORY_ROOT + "/etc/geometry/mitscenes/" + sceneName, scene);
        return scene;
    }

    /**
    The meshes of the scene as one `TriangleMeshGroup` body, placed and
    shaded as the first mesh body, with the camera, background and lights
    of the scene
    */
    private static SimpleScene groupMeshes(SimpleScene meshScene)
    {
        SimpleScene scene = new SimpleScene();
        ArrayList<TriangleMesh> meshes = new ArrayList<TriangleMesh>();
        SimpleBody firstMeshBody = null;

        for ( int i = 0; i < meshScene.getSimpleBodies().size(); i++ ) {
            SimpleBody body = meshScene.getSimpleBodies().get(i);
            Geometry geometry = body.getGeometry();
            if ( geometry instanceof TriangleMesh mesh ) {
                meshes.add(mesh);
                if ( firstMeshBody == null ) {
                    firstMeshBody = body;
                }
            }
        }
        SimpleBody groupBody = new SimpleBody();
        groupBody.setGeometry(new TriangleMeshGroup(meshes));
        groupBody.setPosition(firstMeshBody.getPosition());
        groupBody.setRotation(firstMeshBody.getRotation());
        groupBody.setRotationInverse(firstMeshBody.getRotationInverse());
        groupBody.setMaterial(firstMeshBody.getMaterial());
        scene.addBody(groupBody);
        scene.addCamera(meshScene.getActiveCamera());
        scene.addBackground(meshScene.getActiveBackground());
        for ( int i = 0; i < meshScene.getLights().size(); i++ ) {
            scene.addLight(meshScene.getLights().get(i));
        }
        return scene;
    }

    private static int countDifferentPixels(RGBImageUncompressed expected,
        RGBImageUncompressed actual)
    {
        int differentPixels = 0;
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                RGBPixel a = expected.getPixelRgb(x, y);
                RGBPixel b = actual.getPixelRgb(x, y);
                if ( a.r != b.r || a.g != b.g || a.b != b.b ) {
                    differentPixels++;
                }
            }
        }
        return differentPixels;
    }

    private static int countObjectPixels(RGBImageUncompressed image)
    {
        int objectPixels = 0;
        RGBPixel backgroundPixel = image.getPixelRgb(0, 0);
        for ( int y = 0; y < HEIGHT; y++ ) {
            for ( int x = 0; x < WIDTH; x++ ) {
                RGBPixel p = image.getPixelRgb(x, y);
                if ( p.r != backgroundPixel.r || p.g != backgroundPixel.g ||
                     p.b != backgroundPixel.b ) {
                    objectPixels++;
                }
            }
        }
        return objectPixels;
    }

    /**
    Traces the prepared snapshot of the scene serially and then with each
    thread count (twice per raytracer, as threads are reused between images)
    @return the number of pixels that differ from the serial image, summed
    over the thread counts; -1 if the serial image shows no object
    */
    private static int raytraceAtThreadCounts(SimpleScene scene,
        TriangleMeshAccelerationMethod method)
    {
        int processors = Runtime.getRuntime().availableProcessors();
        int[] threadCounts = {1, 2, processors, 4 * processors};
        SimpleSceneSnapshot snapshot =
            scene.exportToSimpleSceneSnapshot(WIDTH, HEIGHT);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed serialImage = new RGBImageUncompressed();
        int differentPixels = 0;

        quality.setMeshAccelerationMethod(method);
        SimpleRaytracer.prepareAccelerationStructures(
            snapshot.getSimpleBodies(), quality);
        serialImage.init(WIDTH, HEIGHT);
        new SimpleRaytracer().execute(serialImage, quality, snapshot, null);
        if ( countObjectPixels(serialImage) <= 100 ) {
            return -1;
        }
        for ( int i = 0; i < threadCounts.length; i++ ) {
            ParallelRaytracer parallelRaytracer =
                new ParallelRaytracer(threadCounts[i]);
            for ( int pass = 0; pass < 2; pass++ ) {
                RGBImageUncompressed parallelImage = new RGBImageUncompressed();
                parallelImage.init(WIDTH, HEIGHT);
                parallelRaytracer.execute(parallelImage, quality, snapshot, false);
                differentPixels += countDifferentPixels(serialImage, parallelImage);
            }
            parallelRaytracer.dispose();
        }
        return differentPixels;
    }

    @Test
    void given_meshScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing()
        throws Exception
    {
        // Arrange
        SimpleScene scene = readScene("cow.ray");

        // Action
        int differentPixels = raytraceAtThreadCounts(
            scene, TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        assertThat(differentPixels).isZero();
    }

    @Test
    void given_meshScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing()
        throws Exception
    {
        // Arrange
        SimpleScene scene = readScene("cow.ray");

        // Action
        int differentPixels = raytraceAtThreadCounts(
            scene, TriangleMeshAccelerationMethod.VOXEL_GRID);

        // Assert
        assertThat(differentPixels).isZero();
    }

    @Test
    void given_meshGroupScene_when_raytracingWithBvhAtSeveralThreadCounts_then_imagesEqualSerialRaytracing()
        throws Exception
    {
        // Arrange
        SimpleScene scene = groupMeshes(readScene("cow.ray"));

        // Action
        int differentPixels = raytraceAtThreadCounts(
            scene, TriangleMeshAccelerationMethod.WALD2007_BINNED_SAH);

        // Assert
        assertThat(differentPixels).isZero();
    }

    @Test
    void given_meshGroupScene_when_raytracingWithGridAtSeveralThreadCounts_then_imagesEqualSerialRaytracing()
        throws Exception
    {
        // Arrange
        SimpleScene scene = groupMeshes(readScene("cow.ray"));

        // Action
        int differentPixels = raytraceAtThreadCounts(
            scene, TriangleMeshAccelerationMethod.VOXEL_GRID);

        // Assert
        assertThat(differentPixels).isZero();
    }
}
