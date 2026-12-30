package vsdk.toolkit.render.raytracing;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.statistics.RenderRayStatistics;
import vsdk.toolkit.environment.background.SimpleBackground;
import vsdk.toolkit.environment.camera.Camera;
import vsdk.toolkit.environment.light.AmbientLight;
import vsdk.toolkit.environment.material.RendererConfiguration;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.environment.scene.SimpleSceneSnapshot;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectGt;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.render.raytracing.RefractionTestSupport.createSphere;
import static vsdk.toolkit.render.raytracing.RefractionTestSupport.glass;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/render/raytracing/RefractionRenderTest.cpp`;
each test method has the name of its cpp test.
*/
class RefractionRenderTest
{
    @Test
    void given_glassWithIndexOfAir_when_raytracing_then_sphereIsInvisible()
    {
        // 1. Arrange
        int width = 41;
        int height = 41;
        SimpleScene scene = new SimpleScene();
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(45), Math.toRadians(-35), 0));
        SimpleBackground background = new SimpleBackground();
        background.setColor(0.2, 0.6, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addLight(new AmbientLight(new ColorRgb(1, 1, 1)));
        SimpleMaterial clear = new SimpleMaterial();
        clear = clear.withAmbient(new ColorRgb(0, 0, 0)).withDiffuse(new ColorRgb(0, 0, 0))
                     .withSpecular(new ColorRgb(0, 0, 0)).withRefractionCoefficient(1.0)
                     .withIndexOfRefraction(1.0);
        scene.addBody(createSphere(new Vector3Dd(0, 0, 0), clear));
        SimpleSceneSnapshot snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);

        SimpleRaytracer raytracer = new SimpleRaytracer();
        RGBPixel corner = new RGBPixel();
        RGBPixel center = new RGBPixel();

        // Action
        raytracer.execute(image, quality, snapshot, null, null);
        image.getPixelRgb(0, 0, corner);
        image.getPixelRgb(width / 2, height / 2, center);

        // Assert
        expectEq(corner.getR(), center.getR());
        expectEq(corner.getG(), center.getG());
        expectEq(corner.getB(), center.getB());

        // Action
        // Control: the same sphere with a little ambient reflectance is seen at the center.
        scene.getSimpleBodies().get(0).setMaterial(new SimpleMaterial(clear.withAmbient(new ColorRgb(1, 0, 0))));
        snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        raytracer.execute(image, quality, snapshot, null, null);
        image.getPixelRgb(width / 2, height / 2, center);

        // Assert
        expectNe(corner.getR(), center.getR());
    }

    @Test
    void given_clearAndGlassSpheres_when_raytracing_then_secondaryRaysAreCounted()
    {
        // 1. Arrange
        int width = 41;
        int height = 41;
        SimpleScene scene = new SimpleScene();
        Camera camera = new Camera();
        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(
            Math.toRadians(45), Math.toRadians(-35), 0));
        SimpleBackground background = new SimpleBackground();
        background.setColor(0.2, 0.6, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addLight(new AmbientLight(new ColorRgb(1, 1, 1)));
        SimpleMaterial clear = new SimpleMaterial();
        clear = clear.withRefractionCoefficient(1.0).withIndexOfRefraction(1.0);
        scene.addBody(createSphere(new Vector3Dd(0, 0, 0), clear));
        RendererConfiguration quality = new RendererConfiguration();
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(width, height);

        // Index of air: the rays cross the sphere without bending
        SimpleSceneSnapshot snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        SimpleRaytracer raytracer = new SimpleRaytracer();

        // Action
        raytracer.execute(image, quality, snapshot, null, null);
        RenderRayStatistics clearRays = new RenderRayStatistics();
        clearRays.add(raytracer.getRayStatistics());

        // Assert
        expectGt(clearRays.getTransmittedRays(), 0);
        expectEq(clearRays.getRefractedRays(), 0);
        expectEq(clearRays.getReflectedRays(), 0);
        // Every secondary ray is traced for its nearest hit as the camera rays
        expectEq(clearRays.getRays(), (long)width * height + clearRays.getTransmittedRays());

        // Action
        // Glass: the same paths are bent (and may be totally reflected inside)
        raytracer.clearRayStatistics();
        scene.getSimpleBodies().get(0).setMaterial(new SimpleMaterial(glass(1.0)));
        snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        raytracer.execute(image, quality, snapshot, null, null);

        // Assert
        RenderRayStatistics glassRays = raytracer.getRayStatistics();
        expectGt(glassRays.getRefractedRays(), 0);
        expectEq(glassRays.getTransmittedRays(), 0);
        expectEq(glassRays.getRays(), (long)width * height + glassRays.getReflectedRays()
            + glassRays.getRefractedRays() + glassRays.getTransmittedRays());
    }
}
