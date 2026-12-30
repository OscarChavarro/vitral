import { describe, expect, it } from "vitest";
import { Math as JavaMath } from "java/lang/Math.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { WrlCameraMapping } from "vsdk/toolkit/io/geometry/vrml/WrlCameraMapping.js";

class WrlCameraMappingTest {
    /**
    VRML is Y up, VITRAL Z up: +90 degrees about X
    */
    private static yUpToZUp(): Matrix4x4d {
        return new Matrix4x4d().axisRotation(Math.PI / 2.0, new Vector3Dd(1, 0, 0));
    }

    private static expectNear(a: Vector3Dd, b: Vector3Dd, tolerance: number = WrlCameraMappingTest.TOLERANCE): void {
        expect(JavaMath.abs(a.x() - b.x())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.y() - b.y())).toBeLessThanOrEqual(tolerance);
        expect(JavaMath.abs(a.z() - b.z())).toBeLessThanOrEqual(tolerance);
    }

    private static readonly TOLERANCE: number = 1e-12;

    public DefaultViewpointIsTheDefaultVitralView(): void {
        let camera: Camera = new Camera();
        WrlCameraMapping.applyViewpoint(
            new Vector3Dd(0, 0, 10),
            new Vector3Dd(0, 0, 1),
            0.0,
            WrlCameraMapping.getDefaultFieldOfView(),
            WrlCameraMappingTest.yUpToZUp(),
            camera,
        );
        WrlCameraMappingTest.expectNear(camera.getPosition(), new Vector3Dd(0, -10, 0));
        WrlCameraMappingTest.expectNear(camera.getFront(), new Vector3Dd(0, 1, 0));
        WrlCameraMappingTest.expectNear(camera.getUp(), new Vector3Dd(0, 0, 1));
        WrlCameraMappingTest.expectNear(camera.getLeft(), new Vector3Dd(-1, 0, 0));
        expect(JavaMath.abs(camera.getFov() - 45.0)).toBeLessThanOrEqual(1e-4);
    }

    public CameraViewpointCameraRoundTrip(): void {
        let toVitral: Matrix4x4d = WrlCameraMappingTest.yUpToZUp();
        let toVrml: Matrix4x4d = toVitral.inverse();
        let count: number = 0;
        for (let ax: number = -1.0; ax <= 1.0; ax += 0.5) {
            for (let ay: number = -1.0; ay <= 1.0; ay += 0.5) {
                for (let angle: number = 0.0; angle <= Math.PI + 1e-9; angle += Math.PI / 6.0) {
                    let axis: Vector3Dd = new Vector3Dd(ax, ay, 0.7);
                    let first: Camera = new Camera();
                    first.updateViewportResize(640, 480);
                    WrlCameraMapping.applyViewpoint(new Vector3Dd(ax, ay, 3), axis, angle, 0.6, toVitral, first);

                    let position: Vector3Dd[] = [new Vector3Dd()];
                    let outAxis: Vector3Dd[] = [new Vector3Dd()];
                    let outAngle: Float64Array = new Float64Array([0.0]);
                    let fieldOfView: Float64Array = new Float64Array([0.0]);
                    WrlCameraMapping.computeViewpoint(first, toVrml, position, outAxis, outAngle, fieldOfView);
                    expect(JavaMath.abs(outAxis[0]!.length() - 1.0)).toBeLessThanOrEqual(
                        WrlCameraMappingTest.TOLERANCE,
                    );
                    expect(outAngle[0]).toBeGreaterThanOrEqual(0.0);
                    expect(outAngle[0]).toBeLessThanOrEqual(Math.PI + WrlCameraMappingTest.TOLERANCE);
                    expect(JavaMath.abs(fieldOfView[0]! - 0.6)).toBeLessThanOrEqual(WrlCameraMappingTest.TOLERANCE);
                    WrlCameraMappingTest.expectNear(position[0]!, new Vector3Dd(ax, ay, 3));

                    let second: Camera = new Camera();
                    second.updateViewportResize(640, 480);
                    WrlCameraMapping.applyViewpoint(
                        position[0]!,
                        outAxis[0]!,
                        outAngle[0]!,
                        fieldOfView[0]!,
                        toVitral,
                        second,
                    );
                    WrlCameraMappingTest.expectNear(second.getFront(), first.getFront(), 1e-9);
                    WrlCameraMappingTest.expectNear(second.getUp(), first.getUp(), 1e-9);
                    WrlCameraMappingTest.expectNear(second.getLeft(), first.getLeft(), 1e-9);
                    count++;
                }
            }
        }
        expect(count).toEqual(175);
    }

    /**
    An upside down view: half a turn about the view direction, where an axis from a cross product vanishes
    */
    public UpsideDownCameraHasAHalfTurn(): void {
        let camera: Camera = new Camera();
        camera.setPosition(new Vector3Dd(0, 0, 5));
        camera.setFocusedPositionDirect(new Vector3Dd(0, 0, 4));
        camera.setUpDirect(new Vector3Dd(0, -1, 0));
        camera.setLeftDirect(new Vector3Dd(0, -1, 0).crossProduct(new Vector3Dd(0, 0, -1)));
        camera.updateVectors();
        let position: Vector3Dd[] = [new Vector3Dd()];
        let axis: Vector3Dd[] = [new Vector3Dd()];
        let angle: Float64Array = new Float64Array([0.0]);
        let fieldOfView: Float64Array = new Float64Array([0.0]);
        WrlCameraMapping.computeViewpoint(camera, new Matrix4x4d(), position, axis, angle, fieldOfView);
        expect(JavaMath.abs(angle[0]! - Math.PI)).toBeLessThanOrEqual(WrlCameraMappingTest.TOLERANCE);
        expect(JavaMath.abs(JavaMath.abs(axis[0]!.z()) - 1.0)).toBeLessThanOrEqual(WrlCameraMappingTest.TOLERANCE);

        let back: Camera = new Camera();
        WrlCameraMapping.applyViewpoint(position[0]!, axis[0]!, angle[0]!, fieldOfView[0]!, new Matrix4x4d(), back);
        WrlCameraMappingTest.expectNear(back.getUp(), new Vector3Dd(0, -1, 0));
        WrlCameraMappingTest.expectNear(back.getFront(), new Vector3Dd(0, 0, -1));
    }

    /**
    fieldOfView is the angle of the smaller side: the width for a portrait viewport
    */
    public FieldOfViewTakesTheSmallerSide(): void {
        expect(JavaMath.abs(WrlCameraMapping.verticalDegrees(Math.PI / 2.0, 2.0) - 90.0)).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );
        let portrait: number = WrlCameraMapping.verticalDegrees(Math.PI / 2.0, 0.5);
        expect(JavaMath.abs(JavaMath.tan((portrait * Math.PI) / 360.0) * 0.5 - 1.0)).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );
        expect(JavaMath.abs(WrlCameraMapping.fieldOfViewOf(portrait, 0.5) - Math.PI / 2.0)).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );

        let camera: Camera = new Camera();
        camera.updateViewportResize(300, 600);
        WrlCameraMapping.applyViewpoint(
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(0, 0, 1),
            0.0,
            1.0,
            new Matrix4x4d(),
            camera,
        );
        expect(JavaMath.abs(camera.getFov() - WrlCameraMapping.verticalDegrees(1.0, 0.5))).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );
        expect(camera.getFov()).toBeGreaterThan((1.0 * 180.0) / Math.PI);
    }

    /**
    A scaled and sheared parent keeps the view direction of the transformed axes, orthonormal
    */
    public ScaledPlacementGivesAnOrthonormalCamera(): void {
        let placement: Matrix4x4d = new Matrix4x4d()
            .scale(2, 1, 0.5)
            .multiply(new Matrix4x4d().axisRotation(0.3, new Vector3Dd(1, 1, 0)));
        let camera: Camera = new Camera();
        WrlCameraMapping.applyViewpoint(new Vector3Dd(1, 2, 3), new Vector3Dd(0, 1, 0), 0.4, 0.8, placement, camera);
        expect(JavaMath.abs(camera.getFront().dotProduct(camera.getUp()) - 0.0)).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );
        expect(JavaMath.abs(camera.getFront().dotProduct(camera.getLeft()) - 0.0)).toBeLessThanOrEqual(
            WrlCameraMappingTest.TOLERANCE,
        );
        expect(JavaMath.abs(camera.getUp().length() - 1.0)).toBeLessThanOrEqual(WrlCameraMappingTest.TOLERANCE);
        WrlCameraMappingTest.expectNear(camera.getPosition(), placement.multiply(new Vector3Dd(1, 2, 3)));
        let expectedFront: Vector3Dd = placement
            .multiply(new Matrix4x4d().axisRotation(0.4, new Vector3Dd(0, 1, 0)).multiply(new Vector3Dd(0, 0, -1)))
            .normalized();
        WrlCameraMappingTest.expectNear(camera.getFront(), expectedFront);
    }
}

describe("WrlCameraMappingTest", () => {
    it("DefaultViewpointIsTheDefaultVitralView", () => {
        new WrlCameraMappingTest().DefaultViewpointIsTheDefaultVitralView();
    });
    it("CameraViewpointCameraRoundTrip", () => {
        new WrlCameraMappingTest().CameraViewpointCameraRoundTrip();
    });
    it("UpsideDownCameraHasAHalfTurn", () => {
        new WrlCameraMappingTest().UpsideDownCameraHasAHalfTurn();
    });
    it("FieldOfViewTakesTheSmallerSide", () => {
        new WrlCameraMappingTest().FieldOfViewTakesTheSmallerSide();
    });
    it("ScaledPlacementGivesAnOrthonormalCamera", () => {
        new WrlCameraMappingTest().ScaledPlacementGivesAnOrthonormalCamera();
    });
});
