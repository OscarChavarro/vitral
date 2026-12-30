// Port of java/base/src/test/vsdk/toolkit/gui/gizmo/RayGizmoPresentationTest.java
import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { ColorRgb } from "vsdk/toolkit/common/color/ColorRgb.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import type { Light } from "vsdk/toolkit/environment/light/Light.js";
import { PointLight } from "vsdk/toolkit/environment/light/PointLight.js";
import { RayGizmo } from "vsdk/toolkit/gui/gizmo/RayGizmo.js";

/**
Exercises the presentation decisions of the ray gizmo shared by its
renderers: lights, surface configuration and the roll indicator.
*/
describe("RayGizmoPresentationTest", () => {
    const EPS = 1.0e-9;

    it("given_noLights_when_selected_then_aWhiteLightIsAtTheCamera", () => {
        // 1. Arrange
        const camera = new Camera();
        camera.setPosition(new Vector3Dd(1, 2, 3));

        // Action
        const fromNull = RayGizmo.selectLights(null, camera);
        const fromEmpty = RayGizmo.selectLights([], camera);

        // Assert
        expect(fromNull).toHaveLength(1);
        expect(fromEmpty).toHaveLength(1);
        expect(Vector3Dd.distance(fromNull[0]!.getPosition(), new Vector3Dd(1, 2, 3))).toBeLessThan(EPS);
        expect(fromNull[0]!.getEmission().equals(new ColorRgb(1, 1, 1))).toBe(true);
    });

    it("given_sceneLights_when_selected_then_areKept", () => {
        // 1. Arrange
        const lights: Light[] = [new PointLight(new Vector3Dd(0, 0, 9), new ColorRgb(1, 0, 0))];

        // Action
        const selected = RayGizmo.selectLights(lights, new Camera());

        // Assert
        expect(selected).toBe(lights);
    });

    it("given_surfaceQualityAndMaterial_when_created_then_areLitSurfacesInYellow", () => {
        // Action
        const quality = RayGizmo.createSurfaceQuality();
        const material = RayGizmo.createRollIndicatorMaterial();

        // Assert
        expect(quality.isSurfacesSet()).toBe(true);
        expect(quality.isWiresSet()).toBe(false);
        expect(quality.isPointsSet()).toBe(false);
        expect(quality.isTextureSet()).toBe(false);
        expect(material.getDiffuse().equals(new ColorRgb(1.0, 0.9, 0.0))).toBe(true);
        expect(material.getPhongExponent()).toBe(64.0);
    });

    it("given_rollAngle_when_transformationAsked_then_turnsTheArrowFrameAroundZ", () => {
        // 1. Arrange
        const gizmo = new RayGizmo(null, 0);
        gizmo.setRay(new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(0, 0, 1)), JavaMath.toRadians(90));
        gizmo.acquireSnapshot();
        const camera = new Camera();
        camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);

        // Action
        const arrow = gizmo.getRollIndicatorModelMatrix(camera);
        const fin = gizmo.getRollIndicatorTransformation(camera);

        // Assert
        // The local +X of the fin is the local +Y of the arrow
        const finX = fin.multiply(new Vector3Dd(1, 0, 0));
        const arrowY = arrow.multiply(new Vector3Dd(0, 1, 0));
        expect(Math.abs(finX.x() - arrowY.x())).toBeLessThanOrEqual(EPS);
        expect(Math.abs(finX.y() - arrowY.y())).toBeLessThanOrEqual(EPS);
        expect(Math.abs(finX.z() - arrowY.z())).toBeLessThanOrEqual(EPS);
    });
});
