package vsdk.toolkit.render.raytracing;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.geometry.Geometry;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.light.PointLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;
import vsdk.toolkit.environment.camera.CameraSnapshot;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.media.image.ZBuffer;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.offset;

class ParallelRaytracerTest
{
    private static SimpleBody createBody(Geometry geometry, Vector3Dd position)
    {
        SimpleBody body = new SimpleBody();
        SimpleMaterial material = new SimpleMaterial();

        material = material.withDiffuse(new ColorRgb(0.8, 0.5, 0.3));
        body.setGeometry(geometry);
        body.setPosition(position);
        body.setRotation(new Matrix4x4d());
        body.setRotationInverse(new Matrix4x4d());
        body.setMaterial(material);
        return body;
    }

    private static SimpleSceneSnapshot createSnapshot(int width, int height)
    {
        SimpleScene scene = new SimpleScene();
        Camera camera = new Camera();
        SimpleBackground background = new SimpleBackground();

        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(45), Math.toRadians(-35), 0));
        background.setColor(0.2, 0.3, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addBody(createBody(new Sphere(1.0), new Vector3Dd(0, 0, 0)));
        scene.addBody(createBody(new Box(1, 2, 1), new Vector3Dd(1.5, 0, 0)));
        scene.addLight(new PointLight(new Vector3Dd(3, -3, 4), new ColorRgb(1, 1, 1)));
        return scene.exportToSimpleSceneSnapshot(width, height);
    }

    @Test
    void given_scene_when_raytracingInParallel_then_imageEqualsSerialRaytracing()
    {
        // 1. Arrange
        int width = 97;
        int height = 61;
        SimpleSceneSnapshot snapshot = createSnapshot(width, height);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed serialImage = new RGBImageUncompressed();
        RGBImageUncompressed parallelImage = new RGBImageUncompressed();
        ParallelRaytracer parallelRaytracer = new ParallelRaytracer(4);
        serialImage.init(width, height);
        parallelImage.init(width, height);

        // Action
        new SimpleRaytracer().execute(serialImage, quality, snapshot, null);
        parallelRaytracer.execute(parallelImage, quality, snapshot, false);
        // Threads are reused between images
        parallelRaytracer.execute(parallelImage, quality, snapshot, false);
        parallelRaytracer.dispose();

        // Assert
        int differentPixels = 0;
        int objectPixels = 0;
        RGBPixel backgroundPixel = serialImage.getPixelRgb(0, 0);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                RGBPixel expected = serialImage.getPixelRgb(x, y);
                RGBPixel actual = parallelImage.getPixelRgb(x, y);
                if ( expected.getR() != actual.getR() || expected.getG() != actual.getG() ||
                     expected.getB() != actual.getB() ) {
                    differentPixels++;
                }
                if ( expected.getR() != backgroundPixel.getR() || expected.getG() != backgroundPixel.getG() ||
                     expected.getB() != backgroundPixel.getB() ) {
                    objectPixels++;
                }
            }
        }
        assertThat(objectPixels).isGreaterThan(100);
        assertThat(differentPixels).isZero();
    }

    @Test
    void given_defaultConstructor_when_created_then_usesOneThreadPerProcessor()
    {
        // Action
        ParallelRaytracer raytracer = new ParallelRaytracer();

        // Assert
        assertThat(raytracer.getNumberOfThreads())
            .isEqualTo(Runtime.getRuntime().availableProcessors());
    }

    @Test
    void given_scene_when_raytracingInParallel_then_rayStatisticsEqualSerial()
    {
        // 1. Arrange
        int width = 97;
        int height = 61;
        SimpleSceneSnapshot snapshot = createSnapshot(width, height);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed image = new RGBImageUncompressed();
        ParallelRaytracer parallelRaytracer = new ParallelRaytracer(4);
        image.init(width, height);

        // Action
        SimpleRaytracer serialRaytracer = new SimpleRaytracer();
        serialRaytracer.execute(image, quality, snapshot, null, null);
        parallelRaytracer.execute(image, quality, snapshot, false);
        // Each call reports its own rays, not the sum of the calls
        parallelRaytracer.execute(image, quality, snapshot, false);
        parallelRaytracer.dispose();

        // Assert
        // Diffuse bodies spawn no secondary rays, so there is one
        // nearest-hit ray per pixel, plus shadow rays from the lit points
        RenderRayStatistics serial = serialRaytracer.getRayStatistics();
        RenderRayStatistics parallel = parallelRaytracer.getRayStatistics();
        assertThat(serial.getRays()).isEqualTo((long)width * height);
        assertThat(serial.getShadowRays()).isGreaterThan(0);
        assertThat(serial.getReflectedRays()).isZero();
        assertThat(serial.getRefractedRays()).isZero();
        assertThat(serial.getTransmittedRays()).isZero();
        assertThat(parallel.getRays()).isEqualTo(serial.getRays());
        assertThat(parallel.getShadowRays()).isEqualTo(serial.getShadowRays());
        assertThat(parallel.getReflectedRays()).isEqualTo(serial.getReflectedRays());
        assertThat(parallel.getRefractedRays()).isEqualTo(serial.getRefractedRays());
        assertThat(parallel.getTransmittedRays()).isEqualTo(serial.getTransmittedRays());

        // Action
        serialRaytracer.clearRayStatistics();

        // Assert
        assertThat(serialRaytracer.getRayStatistics().getRays()).isZero();
    }

    /// A box that can not be intersected
    private static final class FailingBox extends Box
    {
        FailingBox()
        {
            super(2, 2, 2);
        }

        @Override
        public boolean doIntersectionFirstHit(Ray inRay, RayHit outHit)
        {
            throw new IllegalStateException("Injected failure");
        }
    }

    private static RGBImageUncompressed createImage(int width, int height)
    {
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);
        return image;
    }

    @Test
    void given_wrongNumberOfThreads_when_created_then_isRejected()
    {
        // Action / Assert
        assertThatThrownBy(() -> new ParallelRaytracer(0)).isInstanceOf(IllegalArgumentException.class);
    }

    @Test
    void given_depthBuffers_when_raytracing_then_ownAndGivenOnesAreTheSerialOne()
    {
        // 1. Arrange
        int width = 32;
        int height = 24;
        SimpleSceneSnapshot snapshot = createSnapshot(width, height);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed image = createImage(width, height);
        ZBuffer serial = new ZBuffer(width, height);
        ZBuffer given = new ZBuffer(width, height);
        ZBuffer untouched = new ZBuffer(width, height);
        ZBuffer smaller = new ZBuffer(width, height - 1);
        ParallelRaytracer raytracer = new ParallelRaytracer(3);
        untouched.setZ(5, 6, 0.75f);
        new SimpleRaytracer().execute(image, quality, snapshot, null, serial, DepthBufferMode.RAY_DISTANCE, 0, 0,
            width, height);

        // Action
        raytracer.setDepthBufferMode(DepthBufferMode.RAY_DISTANCE);
        raytracer.execute(image, quality, snapshot, false);
        raytracer.execute(image, given, DepthBufferMode.RAY_DISTANCE, quality, snapshot, false);
        raytracer.execute(image, untouched, DepthBufferMode.NONE, quality, snapshot, false);

        // Assert
        assertThat(raytracer.getDepthBufferMode()).isEqualTo(DepthBufferMode.RAY_DISTANCE);
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                assertThat(raytracer.getDepthBuffer().getZ(x, y)).isEqualTo(serial.getZ(x, y));
                assertThat(given.getZ(x, y)).isEqualTo(serial.getZ(x, y));
            }
        }
        assertThat(untouched.getZ(5, 6)).isEqualTo(0.75f);
        assertThatThrownBy(() ->
            raytracer.execute(image, smaller, DepthBufferMode.RAY_DISTANCE, quality, snapshot, false))
            .isInstanceOf(IllegalArgumentException.class);
        raytracer.setDepthBufferMode(DepthBufferMode.NONE);
        assertThat(raytracer.getDepthBuffer()).isNull();
        raytracer.dispose();
    }

    @Test
    void given_depthRange_when_raytracing_then_theBackgroundIsAtItsFarValue()
    {
        // 1. Arrange
        int width = 32;
        int height = 24;
        ParallelRaytracer raytracer = new ParallelRaytracer(3);

        // Action
        raytracer.setOpenGlDepthRange(0.25, 0.5);
        raytracer.setDepthBufferMode(DepthBufferMode.OPENGL_DEPTH);
        raytracer.execute(createImage(width, height), new RendererConfiguration(), createSnapshot(width, height),
            false);
        raytracer.dispose();

        // Assert: the center of the image sees the bodies, its corner does not
        assertThat(raytracer.getOpenGlDepthRangeNear()).isEqualTo(0.25);
        assertThat(raytracer.getOpenGlDepthRangeFar()).isEqualTo(0.5);
        assertThat(raytracer.getDepthBuffer().getZ(0, 0)).isEqualTo(0.5f);
        assertThat(raytracer.getDepthBuffer().getZ(width / 2, height / 2)).isBetween(0.2501f, 0.4999999f);
    }

    @Test
    void given_reportOfProgress_when_raytracing_then_theImageIsTheSame()
    {
        // 1. Arrange
        int width = 32;
        int height = 24;
        SimpleSceneSnapshot snapshot = createSnapshot(width, height);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed silent = createImage(width, height);
        RGBImageUncompressed reported = createImage(width, height);
        ParallelRaytracer raytracer = new ParallelRaytracer(3);
        raytracer.execute(silent, quality, snapshot, false);

        // Action
        raytracer.execute(reported, quality, snapshot, true);
        raytracer.dispose();

        // Assert
        RGBPixel expected = new RGBPixel();
        RGBPixel actual = new RGBPixel();
        for ( int y = 0; y < height; y++ ) {
            for ( int x = 0; x < width; x++ ) {
                silent.getPixelRgb(x, y, expected);
                reported.getPixelRgb(x, y, actual);
                assertThat(new byte[] {actual.getR(), actual.getG(), actual.getB()})
                    .containsExactly(expected.getR(), expected.getG(), expected.getB());
            }
        }
    }

    @Test
    void given_emptyImage_when_raytracing_then_thereAreNoRays()
    {
        // 1. Arrange
        SimpleSceneSnapshot snapshot = createSnapshot(8, 8);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed image = new RGBImageUncompressed();
        ParallelRaytracer raytracer = new ParallelRaytracer(2);

        // Action
        raytracer.execute(image, quality, snapshot, false);
        raytracer.execute(image, null, DepthBufferMode.NONE, quality, snapshot, false);

        // Assert
        assertThat(raytracer.getRayStatistics().getRays()).isZero();
    }

    @Test
    void given_failingGeometry_when_raytracing_then_theCallFails()
    {
        // 1. Arrange
        SimpleSceneSnapshot scene = createSnapshot(16, 12);
        ArrayList<SimpleBody> bodies = new ArrayList<SimpleBody>(scene.getSimpleBodies());
        bodies.add(createBody(new FailingBox(), new Vector3Dd(0, 0, 1.5)));
        SimpleSceneSnapshot snapshot = new SimpleSceneSnapshot(bodies, scene.getLights(), scene.getBackground(),
            scene.getCameraSnapshot());
        ParallelRaytracer raytracer = new ParallelRaytracer(2);

        // Action / Assert
        assertThatThrownBy(() ->
            raytracer.execute(createImage(16, 12), new RendererConfiguration(), snapshot, false))
            .isInstanceOf(IllegalStateException.class).hasMessage("Parallel raytracing failed");
        raytracer.dispose();
    }

    @Test
    void given_perspectiveCamera_when_encodingDepths_then_theyAreThoseOfGlFrustum()
    {
        // 1. Arrange: near 1 and far 3, so ndc = 2 - 3/depth
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 0));
        camera.setNearPlaneDistance(1);
        camera.setFarPlaneDistance(3);
        camera.updateVectors();
        CameraSnapshot snapshot = camera.exportToCameraSnapshot();
        DepthBufferEncoder encoder = new DepthBufferEncoder(DepthBufferMode.OPENGL_DEPTH, snapshot);
        DepthBufferEncoder half = new DepthBufferEncoder(DepthBufferMode.OPENGL_DEPTH, snapshot, 0.5, 1.0);

        // Action / Assert
        assertThat(encoder.getMode()).isEqualTo(DepthBufferMode.OPENGL_DEPTH);
        assertThat(encoder.eyeDepthToWindowDepth(1)).isCloseTo(0.0, offset(1e-12));
        assertThat(encoder.eyeDepthToWindowDepth(1.5)).isCloseTo(0.5, offset(1e-12));
        assertThat(encoder.eyeDepthToWindowDepth(3)).isCloseTo(1.0, offset(1e-12));
        assertThat(half.eyeDepthToWindowDepth(1.5)).isCloseTo(0.75, offset(1e-12));
        // Out of the planes and behind the eye they are clamped
        assertThat(encoder.eyeDepthToWindowDepth(10)).isEqualTo(1.0);
        assertThat(encoder.eyeDepthToWindowDepth(0.5)).isEqualTo(0.0);
        assertThat(half.eyeDepthToWindowDepth(-2)).isEqualTo(0.5);
        // A ray of 60 degrees from the front travels the double of its depth
        Vector3Dd front = snapshot.getFront();
        Vector3Dd side = front.crossProduct(new Vector3Dd(0, 0, 1)).normalized();
        Vector3Dd ray = front.multiply(0.5).add(side.multiply(0.5 * Math.sqrt(3.0)));
        assertThat((double)encoder.encode(new Vector3Dd(0, 0, 0), ray, 3)).isCloseTo(0.5, offset(1e-6));
    }

    @Test
    void given_wrongCamera_when_encoderCreated_then_isRejected()
    {
        // 1. Arrange
        Camera camera = new Camera();
        camera.setNearPlaneDistance(3);
        camera.setFarPlaneDistance(3);
        CameraSnapshot snapshot = camera.exportToCameraSnapshot();

        // Action / Assert: ray distances do not use the planes
        assertThatThrownBy(() -> new DepthBufferEncoder(DepthBufferMode.RAY_DISTANCE, null))
            .isInstanceOf(IllegalArgumentException.class);
        assertThatThrownBy(() -> new DepthBufferEncoder(DepthBufferMode.OPENGL_DEPTH, snapshot))
            .isInstanceOf(IllegalArgumentException.class);
        assertThat(new DepthBufferEncoder(DepthBufferMode.RAY_DISTANCE, snapshot).encode(
            new Vector3Dd(1, 2, 3), new Vector3Dd(1, 0, 0), 7)).isEqualTo(7.0f);
    }
}
