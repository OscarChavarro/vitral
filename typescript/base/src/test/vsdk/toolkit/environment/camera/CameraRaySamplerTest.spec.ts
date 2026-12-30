// Port of cpp/base/src/test/vsdk/toolkit/environment/camera/CameraRaySamplerTest.cpp
import { describe, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { CameraRaySampler } from "vsdk/toolkit/environment/camera/CameraRaySampler.js";
import { expectEq, expectFalse, expectNear, expectTrue } from "../../GTestAssertions.js";

const PI = 3.14159265358979323846;

function placeCamera(camera: Camera, projectionMode: number): void {
    camera.setProjectionMode(projectionMode);
    camera.setOrthogonalZoom(0.25);
    camera.setFov(70);
    camera.updateViewportResize(600, 200);
    camera.setPosition(new Vector3Dd(1, -5, 3));
    camera.setFocusedPositionMaintainingOrthogonality(new Vector3Dd(2, 1, 0));
    camera.updateVectors();
}

function expectSameVector(a: Vector3Dd, b: Vector3Dd, tolerance: number): void {
    expectNear(a.x(), b.x(), tolerance);
    expectNear(a.y(), b.y(), tolerance);
    expectNear(a.z(), b.z(), tolerance);
}

describe("CameraRaySamplerTest", () => {
    // The integer position is the lower left corner of the pixel
    it("IntegerPixelIsTheLowerLeftCornerOfThePixel", () => {
        // 1. Arrange
        const modes = [Camera.PROJECTION_MODE_ORTHOGONAL, Camera.PROJECTION_MODE_PERSPECTIVE];

        for (let mode = 0; mode < 2; mode++) {
            const camera = new Camera();
            placeCamera(camera, modes[mode]!);
            const sampler = new CameraRaySampler(camera);

            // 2. Act
            const corner = sampler.generateRay(17, 42);
            const continuous = sampler.generateRayThroughPosition(17.0, 43.0);

            // 3. Assert
            expectEq(corner.getOrigin().x(), continuous.getOrigin().x());
            expectEq(corner.getOrigin().y(), continuous.getOrigin().y());
            expectEq(corner.getOrigin().z(), continuous.getOrigin().z());
            expectEq(corner.getDirection().x(), continuous.getDirection().x());
            expectEq(corner.getDirection().y(), continuous.getDirection().y());
            expectEq(corner.getDirection().z(), continuous.getDirection().z());
        }
    });

    // A sampler of a camera and one of its snapshot give the same rays
    it("CameraAndSnapshotGiveTheSameRays", () => {
        // 1. Arrange
        const modes = [Camera.PROJECTION_MODE_ORTHOGONAL, Camera.PROJECTION_MODE_PERSPECTIVE];

        for (let mode = 0; mode < 2; mode++) {
            const camera = new Camera();
            placeCamera(camera, modes[mode]!);
            const snapshot = camera.exportToCameraSnapshot();

            // 2. Act
            const fromCamera = new CameraRaySampler(camera).generateRayThroughPosition(123.25, 77.5);
            const fromSnapshot = new CameraRaySampler(snapshot).generateRayThroughPosition(123.25, 77.5);

            // 3. Assert
            expectSameVector(fromCamera.getOrigin(), fromSnapshot.getOrigin(), 1.0e-12);
            expectSameVector(fromCamera.getDirection(), fromSnapshot.getDirection(), 1.0e-12);
        }
    });

    // Center, edges and corners of the viewport, in perspective projection
    it("PerspectiveRaysSpanTheFieldOfView", () => {
        // 1. Arrange
        const camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        const sampler = new CameraRaySampler(camera);
        const tanHalfFov = Math.tan((35.0 * PI) / 180.0);

        // 2. Act
        const center = sampler.generateRayThroughPosition(300.0, 100.0).getDirection().normalized();
        const top = sampler.generateRayThroughPosition(300.0, 0.0).getDirection();
        const right = sampler.generateRayThroughPosition(600.0, 100.0).getDirection();

        // 3. Assert
        expectSameVector(center, camera.getFront(), 1.0e-12);
        expectSameVector(sampler.getFront(), camera.getFront(), 0.0);
        expectSameVector(sampler.getLeft(), camera.getLeft(), 0.0);
        expectSameVector(sampler.getUp(), camera.getUp(), 0.0);
        expectSameVector(sampler.getEyePosition(), camera.getPosition(), 0.0);
        expectNear(top.dotProduct(camera.getUp()) / top.dotProduct(camera.getFront()), tanHalfFov, 1.0e-12);
        expectNear(
            -right.dotProduct(camera.getLeft()) / right.dotProduct(camera.getFront()),
            3.0 * tanHalfFov,
            1.0e-12,
        );
        expectNear(sampler.getViewPlaneHeight(), 2.0 * tanHalfFov, 1.0e-12);
        expectNear(sampler.getViewPlaneWidth(), 6.0 * tanHalfFov, 1.0e-12);
    });

    it("OrthogonalViewPlaneSize", () => {
        // 1. Arrange
        const camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_ORTHOGONAL);
        const sampler = new CameraRaySampler(camera);

        // 2. Act
        const left = sampler.generateRayThroughPosition(0.0, 100.0).getOrigin();
        const right = sampler.generateRayThroughPosition(600.0, 100.0).getOrigin();
        const top = sampler.generateRayThroughPosition(300.0, 0.0).getOrigin();
        const bottom = sampler.generateRayThroughPosition(300.0, 200.0).getOrigin();

        // 3. Assert
        expectNear(right.subtract(left).length(), sampler.getViewPlaneWidth(), 1.0e-12);
        expectNear(top.subtract(bottom).length(), sampler.getViewPlaneHeight(), 1.0e-12);
    });

    // projectDirection inverts generateRayThroughPosition, whatever the length
    // of the direction
    it("ProjectDirectionInvertsGenerateRay", () => {
        // 1. Arrange
        const camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        const sampler = new CameraRaySampler(camera);
        const positions = [
            [0.25, 0.25],
            [599.5, 199.5],
            [300.0, 100.0],
            [17.25, 190.5],
            [599.75, 0.5],
        ];

        for (let i = 0; i < 5; i++) {
            const position = positions[i]!;
            const direction = sampler
                .generateRayThroughPosition(position[0]!, position[1]!)
                .getDirection()
                .multiply(7.0);
            const x = [-1.0];
            const y = [-1.0];

            // 2. Act
            const projected = sampler.projectDirection(direction, x, y);

            // 3. Assert
            expectTrue(projected);
            expectNear(x[0]!, position[0]!, 1.0e-9);
            expectNear(y[0]!, position[1]!, 1.0e-9);
        }
    });

    it("ProjectDirectionRejectsDirectionsOutsideTheView", () => {
        // 1. Arrange
        const camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        const sampler = new CameraRaySampler(camera);
        const outside = sampler.generateRayThroughPosition(650.0, 100.0).getDirection();
        const x = [-1.0];
        const y = [-1.0];

        // 2. Act & 3. Assert
        expectFalse(sampler.projectDirection(camera.getFront().multiply(-1.0), x, y));
        expectFalse(sampler.projectDirection(outside, x, y));
        expectEq(-1.0, x[0]);
        expectEq(-1.0, y[0]);

        const orthogonal = new Camera();
        placeCamera(orthogonal, Camera.PROJECTION_MODE_ORTHOGONAL);
        expectFalse(new CameraRaySampler(orthogonal).projectDirection(orthogonal.getFront(), x, y));
    });

    // generateDirection is the ray direction scaled to unit depth
    it("GenerateDirectionHasUnitDepth", () => {
        // 1. Arrange
        const camera = new Camera();
        placeCamera(camera, Camera.PROJECTION_MODE_PERSPECTIVE);
        const sampler = new CameraRaySampler(camera);

        // 2. Act
        const direction = sampler.generateDirection(17.25, 190.5);
        const rayDirection = sampler.generateRayThroughPosition(17.25, 190.5).getDirection();

        // 3. Assert
        expectNear(direction.dotProduct(sampler.getFront()), 1.0, 1.0e-12);
        expectSameVector(direction, rayDirection.multiply(1.0 / rayDirection.dotProduct(sampler.getFront())), 1.0e-12);
        const center = sampler.generateDirection(300.0, 100.0);
        expectSameVector(center, sampler.getFront(), 1.0e-12);
    });
});
