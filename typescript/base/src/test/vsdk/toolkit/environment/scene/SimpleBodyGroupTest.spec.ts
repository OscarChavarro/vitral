import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { SimpleBodyGroup } from "vsdk/toolkit/environment/scene/SimpleBodyGroup.js";

/**
Translation of `java/base/src/test/vsdk/toolkit/environment/scene/SimpleBodyGroupTest.java`.
*/
describe("SimpleBodyGroupTest", () => {
    function bodyAt(geometry: Geometry, x: number, y: number, z: number): SimpleBody {
        const body = new SimpleBody();
        body.setGeometry(geometry);
        body.setPosition(new Vector3Dd(x, y, z));
        return body;
    }

    function downwardRay(x: number, y: number): Ray {
        return new Ray(new Vector3Dd(x, y, 10), new Vector3Dd(0, 0, -1));
    }

    function expectMinMax(group: SimpleBodyGroup, expected: number[]): void {
        const minMax = group.getMinMax();
        expect(minMax).toHaveLength(6);
        for (let i = 0; i < 6; i++) {
            expect(minMax[i]).toBeCloseTo(expected[i]!, 9);
        }
    }

    it("given_aNewGroup_when_read_then_isEmptyAndPlacedAtTheOrigin", () => {
        // 1. Arrange
        const group = new SimpleBodyGroup();

        // Action
        const corner = group.getTransformationMatrix().multiply(new Vector3Dd(1, 2, 3));
        const minMax = group.getMinMax();
        const hit = group.doIntersectionFirstHit(downwardRay(0, 0));

        // Assert
        expect(group.getBodies().size()).toBe(0);
        expect(corner.subtract(new Vector3Dd(1, 2, 3)).length()).toBe(0);
        expect(minMax[0]).toBeGreaterThan(minMax[3]!);
        expect(hit).toBeNull();
    });

    it("given_bodiesPlacedInsideTheGroup_when_intersected_then_hitsThemWhereTheyAre", () => {
        // 1. Arrange
        const group = new SimpleBodyGroup();
        group.getBodies().add(bodyAt(new Sphere(1), 5, 0, 0));
        group.getBodies().add(bodyAt(new Sphere(1), 5, 0, 4));

        // Action
        const overTheBodies = group.doIntersectionFirstHit(downwardRay(5, 0));
        const overTheOrigin = group.doIntersectionFirstHit(downwardRay(0, 0));

        // Assert
        expect(overTheBodies!.getT()).toBeCloseTo(5, 9);
        expect(
            overTheBodies!
                .getOrigin()
                .subtract(new Vector3Dd(5, 0, 10))
                .length(),
        ).toBe(0);
        expect(overTheOrigin).toBeNull();
    });

    it("given_aScaledRotatedAndMovedGroup_when_intersected_then_distanceIsInWorldUnits", () => {
        // 1. Arrange
        const quarterTurn = new Matrix4x4d().axisRotation(Math.PI / 2, 0, 0, 1);
        const group = new SimpleBodyGroup();
        group.getBodies().add(bodyAt(new Sphere(1), 2, 0, 0));
        group.setScale(new Vector3Dd(2, 2, 3));
        group.setRotation(quarterTurn);
        group.setRotationInverse(quarterTurn.inverse());
        group.setPosition(new Vector3Dd(10, 0, 1));

        // Action
        // Center of the body in the world: (2, 0, 0) -> (4, 0, 0) -> (0, 4, 0) -> (10, 4, 1)
        const hit = group.doIntersectionFirstHit(downwardRay(10, 4));
        const miss = group.doIntersectionFirstHit(downwardRay(14, 0));

        // Assert
        expect(hit!.getT()).toBeCloseTo(10 - (1 + 3), 9);
        expect(miss).toBeNull();
    });

    it("given_aGroupScaleThatIsNotInvertible_when_intersected_then_returnsNull", () => {
        // 1. Arrange
        const flat = new SimpleBodyGroup();
        flat.getBodies().add(bodyAt(new Sphere(1), 0, 0, 0));
        const scales = [new Vector3Dd(0, 1, 1), new Vector3Dd(1, 0, 1), new Vector3Dd(1, 1, 0)];

        for (const scale of scales) {
            // Action
            flat.setScale(scale);
            const hit = flat.doIntersectionFirstHit(downwardRay(0, 0));

            // Assert
            expect(hit).toBeNull();
        }
    });

    it("given_placedBodies_when_boundsAreRequested_then_encloseThemInGroupCoordinates", () => {
        // 1. Arrange
        const group = new SimpleBodyGroup();
        const box = bodyAt(new Box(2, 2, 2), 10, 0, 0);
        box.setScale(new Vector3Dd(3, 1, 1));
        box.setRotation(new Matrix4x4d().axisRotation(Math.PI / 2, 0, 0, 1));

        // Action
        group.getBodies().add(bodyAt(new Sphere(1), -5, 0, 0));
        group.getBodies().add(box);
        group.getBodies().add(new SimpleBody());
        group.setPosition(new Vector3Dd(100, 100, 100));

        // Assert
        expectMinMax(group, [-6, -3, -1, 11, 3, 1]);
    });

    it("given_aShearedBody_when_boundsAreRequested_then_usesItsAffinePlacement", () => {
        // 1. Arrange
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 1);
        const shearInverse = Matrix4x4d.identityMatrix().withVal(0, 1, -1);
        const group = new SimpleBodyGroup();
        const body = bodyAt(new Box(2, 2, 2), 0, 0, 0);

        // Action
        const placed = body.setAffinePlacement(shear, shearInverse);
        group.getBodies().add(body);

        // Assert
        expect(placed).toBe(AffinePlacementStatus.Valid);
        expectMinMax(group, [-2, -1, -1, 2, 1, 1]);
    });
});
