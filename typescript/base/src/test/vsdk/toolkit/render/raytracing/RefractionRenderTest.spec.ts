// Port of cpp/base/src/test/vsdk/toolkit/render/raytracing/RefractionRenderTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectGt, expectNe } from "../../GTestAssertions.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { SimpleBackground } from "vsdk/toolkit/environment/background/SimpleBackground.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { AmbientLight } from "vsdk/toolkit/environment/light/AmbientLight.js";
import { RendererConfiguration } from "vsdk/toolkit/environment/material/RendererConfiguration.js";
import { SimpleMaterial } from "vsdk/toolkit/environment/material/SimpleMaterial.js";
import { SimpleScene } from "vsdk/toolkit/environment/scene/SimpleScene.js";
import { RGBImageUncompressed } from "vsdk/toolkit/media/image/RGBImageUncompressed.js";
import { RGBPixel } from "vsdk/toolkit/media/image/RGBPixel.js";
import { SimpleRaytracer } from "vsdk/toolkit/render/raytracing/SimpleRaytracer.js";
import { createSphere, glass } from "./RefractionTestSupport.js";

describe("RefractionRenderTest", () => {
    it("given_glassWithIndexOfAir_when_raytracing_then_sphereIsInvisible", () => {
        // 1. Arrange
        const width = 41;
        const height = 41;
        const scene = new SimpleScene();
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(JavaMath.toRadians(45), JavaMath.toRadians(-35), 0));
        const background = new SimpleBackground();
        background.setColor(0.2, 0.6, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addLight(new AmbientLight(new ColorRgb(1, 1, 1)));
        let clear = new SimpleMaterial();
        clear = clear
            .withAmbient(new ColorRgb(0, 0, 0))
            .withDiffuse(new ColorRgb(0, 0, 0))
            .withSpecular(new ColorRgb(0, 0, 0))
            .withRefractionCoefficient(1.0)
            .withIndexOfRefraction(1.0);
        scene.addBody(createSphere(new Vector3Dd(0, 0, 0), clear));
        let snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        const quality = new RendererConfiguration();
        const image = new RGBImageUncompressed();
        image.init(width, height);

        const raytracer = new SimpleRaytracer();
        raytracer.execute(image, quality, snapshot, null, null);

        const corner = new RGBPixel();
        const center = new RGBPixel();
        image.getPixelRgb(0, 0, corner);
        image.getPixelRgb(Math.trunc(width / 2), Math.trunc(height / 2), center);

        // Control: the same sphere with a little ambient reflectance is seen at the center.
        scene
            .getSimpleBodies()
            .get(0)
            .setMaterial(new SimpleMaterial(clear.withAmbient(new ColorRgb(1, 0, 0))));
        snapshot = scene.exportToSimpleSceneSnapshot(width, height);

        // Action
        raytracer.execute(image, quality, snapshot, null, null);

        // Assert
        expectEq(corner.getR(), center.getR());
        expectEq(corner.getG(), center.getG());
        expectEq(corner.getB(), center.getB());

        // Action
        image.getPixelRgb(Math.trunc(width / 2), Math.trunc(height / 2), center);

        // Assert
        expectNe(corner.getR(), center.getR());
    });

    it("given_clearAndGlassSpheres_when_raytracing_then_secondaryRaysAreCounted", () => {
        // 1. Arrange
        const width = 41;
        const height = 41;
        const scene = new SimpleScene();
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(-5, -5, 5));
        camera.setRotation(new Matrix4x4d().eulerAnglesRotation(JavaMath.toRadians(45), JavaMath.toRadians(-35), 0));
        const background = new SimpleBackground();
        background.setColor(0.2, 0.6, 0.4);
        scene.addCamera(camera);
        scene.addBackground(background);
        scene.addLight(new AmbientLight(new ColorRgb(1, 1, 1)));
        let clear = new SimpleMaterial();
        clear = clear.withRefractionCoefficient(1.0).withIndexOfRefraction(1.0);
        scene.addBody(createSphere(new Vector3Dd(0, 0, 0), clear));
        const quality = new RendererConfiguration();
        const image = new RGBImageUncompressed();
        image.init(width, height);

        // Index of air: the rays cross the sphere without bending
        let snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        const raytracer = new SimpleRaytracer();

        // Action
        raytracer.execute(image, quality, snapshot, null, null);

        // Assert
        const clearRays = raytracer.getRayStatistics();
        expectGt(clearRays.getTransmittedRays(), 0);
        expectEq(0, clearRays.getRefractedRays());
        expectEq(0, clearRays.getReflectedRays());
        // Every secondary ray is traced for its nearest hit as the camera rays
        expectEq(width * height + clearRays.getTransmittedRays(), clearRays.getRays());

        // Action
        // Glass: the same paths are bent (and may be totally reflected inside)
        raytracer.clearRayStatistics();
        scene
            .getSimpleBodies()
            .get(0)
            .setMaterial(new SimpleMaterial(glass(1.0)));
        snapshot = scene.exportToSimpleSceneSnapshot(width, height);
        raytracer.execute(image, quality, snapshot, null, null);

        // Assert
        const glassRays = raytracer.getRayStatistics();
        expectGt(glassRays.getRefractedRays(), 0);
        expectEq(0, glassRays.getTransmittedRays());
        expectEq(
            width * height +
                glassRays.getReflectedRays() +
                glassRays.getRefractedRays() +
                glassRays.getTransmittedRays(),
            glassRays.getRays(),
        );
    });
});
