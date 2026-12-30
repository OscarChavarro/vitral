import { describe, expect, it } from "vitest";
import { Quaterniond } from "vsdk/toolkit/mathCore/linealAlgebra/Quaterniond.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Camera } from "vsdk/toolkit/environment/camera/Camera.js";
import { InfinitePlaneGizmo } from "vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.js";
import { RayGizmo } from "vsdk/toolkit/gui/gizmo/RayGizmo.js";
import { TangibleInterfaceEvent } from "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.js";
import { TangibleInterfaceEvent2InfinitePlaneGizmoMapper } from "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2InfinitePlaneGizmoMapper.js";
import { TangibleInterfaceEvent2RayGizmoMapper } from "vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceGizmoMapperTest.java`.
The poses of the marker groups, in the frame of the real camera, are mapped
to the frame of the virtual camera as a mirror: x and y are mirrored and
scaled by 4 times the depth scale (the middle of the frustum over 0.5), and
the depth is inverted (0.5 m maps to the middle of the frustum), clamped and
moved 14 units toward the camera. The default camera is at (0, -5, 1),
looking along +Y with +Z up and +X right; its frustum goes from 0.05 to 100,
so its depth scale is 100.05.

The ray of a ray gizmo is the -Y axis of the marker group, and its roll the
angle of the +Z axis of the group around the ray; the plane of a plane gizmo
has the +Z axis of the group as normal.
*/
describe("TangibleInterfaceGizmoMapperTest", () => {
    const DEPTH_SCALE = 100.05;
    const HALF = Math.sqrt(0.5);

    function event(position: Vector3Dd, rotation: Quaterniond): TangibleInterfaceEvent {
        return new TangibleInterfaceEvent("rayCube", position, rotation);
    }

    function identity(): Quaterniond {
        return new Quaterniond(new Vector3Dd(0, 0, 0), 1);
    }

    function expectVector(actual: Vector3Dd, x: number, y: number, z: number): void {
        expect(Math.abs(actual.x() - x)).toBeLessThanOrEqual(1e-9);
        expect(Math.abs(actual.y() - y)).toBeLessThanOrEqual(1e-9);
        expect(Math.abs(actual.z() - z)).toBeLessThanOrEqual(1e-9);
    }

    it("given_markerPositions_when_mappingThemToARay_then_mirrorThemAndInvertTheirDepth", () => {
        // 1. Arrange
        const camera = new Camera();
        const mapper = new TangibleInterfaceEvent2RayGizmoMapper(camera);
        const positions = [
            new Vector3Dd(0, 0, 0.5), // the middle of the frustum
            new Vector3Dd(0.1, -0.2, 0.25), // twice as deep, mirrored
            new Vector3Dd(0, 0, 0.01), // clamped at 2.5 times the depth scale
            new Vector3Dd(0, 0, 100), // behind the camera, by the offset
        ];
        const middle = DEPTH_SCALE / 2;
        const expected = [
            [0, -5 + middle - 14, 1],
            [-0.1 * 4 * DEPTH_SCALE, -5 + 2 * middle - 14, 1 + 0.2 * 4 * DEPTH_SCALE],
            [0, -5 + 2.5 * DEPTH_SCALE - 14, 1],
            [0, -5 + (DEPTH_SCALE * 0.25) / 100 - 14, 1],
        ];

        for (let i = 0; i < positions.length; i++) {
            const gizmo = new RayGizmo(() => null, 0);

            // Action
            mapper.map(event(positions[i]!, identity()), gizmo);

            // Assert
            const ray = gizmo.acquireSnapshot()!.getRays()[0]!;
            expectVector(ray.getOrigin(), expected[i]![0]!, expected[i]![1]!, expected[i]![2]!);
            expectVector(ray.getDirection(), 0, 0, -1);
        }
    });

    it("given_markerRotations_when_mappingThemToARay_then_rotateItsDirectionAndRoll", () => {
        // 1. Arrange
        const camera = new Camera();
        const mapper = new TangibleInterfaceEvent2RayGizmoMapper(camera);
        const rotations = [
            identity(),
            new Quaterniond(new Vector3Dd(HALF, 0, 0), HALF), // 90 degrees around X
            new Quaterniond(new Vector3Dd(0, HALF, 0), HALF), // 90 degrees around Y
        ];
        const directions = [
            [0, 0, -1],
            [0, -1, 0],
            [0, 0, -1],
        ];
        const rolls = [-Math.PI / 2, Math.PI, 0];

        for (let i = 0; i < rotations.length; i++) {
            const gizmo = new RayGizmo(() => null, 0);

            // Action
            mapper.map(event(new Vector3Dd(0, 0, 0.5), rotations[i]!), gizmo);

            // Assert
            const snapshot = gizmo.acquireSnapshot()!;
            const direction = snapshot.getRays()[0]!.getDirection();
            expectVector(direction, directions[i]![0]!, directions[i]![1]!, directions[i]![2]!);
            expect(Math.abs(snapshot.getRotationAngleInRadians() - rolls[i]!), "rotation " + i).toBeLessThanOrEqual(
                1e-9,
            );
        }
    });

    it("given_markerPoses_when_mappingThemToAPlane_then_itsNormalIsTheGroupZAxis", () => {
        // 1. Arrange
        const camera = new Camera();
        const mapper = new TangibleInterfaceEvent2InfinitePlaneGizmoMapper(camera);
        const rotations = [
            identity(),
            new Quaterniond(new Vector3Dd(HALF, 0, 0), HALF),
            new Quaterniond(new Vector3Dd(0, HALF, 0), HALF),
        ];
        const normals = [
            [0, 1, 0],
            [0, 0, -1],
            [1, 0, 0],
        ];

        for (let i = 0; i < rotations.length; i++) {
            const gizmo = new InfinitePlaneGizmo();

            // Action
            mapper.map(event(new Vector3Dd(0.1, -0.2, 0.25), rotations[i]!), gizmo);

            // Assert
            const snapshot = gizmo.acquireSnapshot()!;
            // The plane is placed as the ray of the same pose
            expectVector(snapshot.getPoint(), -0.1 * 4 * DEPTH_SCALE, -5 + DEPTH_SCALE - 14, 1 + 0.2 * 4 * DEPTH_SCALE);
            expectVector(snapshot.getNormal(), normals[i]![0]!, normals[i]![1]!, normals[i]![2]!);
        }
    });

    it("given_noEventOrGizmo_when_mappingToAPlane_then_nothingChanges", () => {
        // 1. Arrange
        const mapper = new TangibleInterfaceEvent2InfinitePlaneGizmoMapper(new Camera());
        const gizmo = new InfinitePlaneGizmo();

        // Action
        mapper.map(null, gizmo);
        mapper.map(event(new Vector3Dd(0, 0, 0.5), identity()), null);

        // Assert
        expect(gizmo.acquireSnapshot()).toBeNull();
    });
});
