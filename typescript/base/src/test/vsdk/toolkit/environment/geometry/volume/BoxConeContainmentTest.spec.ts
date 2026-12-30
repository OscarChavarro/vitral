// Port of java/base/src/test/vsdk/toolkit/environment/geometry/volume/BoxConeContainmentTest.java
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Cone } from "vsdk/toolkit/environment/geometry/volume/Cone.js";

/**
Exercises the classification of points against boxes (centered at the
origin) and cones (axis along Z, base at z = 0), as used by the voxelization
of solids.
 */
describe("BoxConeContainmentTest", () => {
    const TOLERANCE = 0.01;

    it("given_box_when_pointsClassified_then_insideLimitAndOutsideAreDistinguished", () => {
        // 1. Arrange
        const box = new Box(2, 4, 6);

        // Action
        const firstContainment = box.doContainmentTest(new Vector3Dd(0.5, -1.5, 2.5), TOLERANCE);
        const secondContainment = box.doContainmentTest(new Vector3Dd(1.0, 0, 0), TOLERANCE);
        const thirdContainment = box.doContainmentTest(new Vector3Dd(0, -2.005, 0), TOLERANCE);
        const fourthContainment = box.doContainmentTest(new Vector3Dd(0, 0, 3.1), TOLERANCE);
        const fifthContainment = box.doContainmentTest(new Vector3Dd(1.5, 0, 0), TOLERANCE);

        // Assert
        expect(firstContainment).toBe(Geometry.INSIDE);
        expect(secondContainment).toBe(Geometry.LIMIT);
        expect(thirdContainment).toBe(Geometry.LIMIT);
        expect(fourthContainment).toBe(Geometry.OUTSIDE);
        expect(fifthContainment).toBe(Geometry.OUTSIDE);
    });

    it("given_cone_when_pointsClassified_then_sideAndCapsAreRespected", () => {
        // 1. Arrange
        // Radius 1 at z = 0, apex at z = 2
        const cone = new Cone(1, 0, 2);

        // Action
        const firstContainment = cone.doContainmentTest(new Vector3Dd(0, 0, 1), TOLERANCE);
        const secondContainment = cone.doContainmentTest(new Vector3Dd(0.45, 0, 1), TOLERANCE);
        const thirdContainment = cone.doContainmentTest(new Vector3Dd(0.6, 0, 1), TOLERANCE);
        const fourthContainment = cone.doContainmentTest(new Vector3Dd(0, 0.5, 1), TOLERANCE);
        const fifthContainment = cone.doContainmentTest(new Vector3Dd(0.2, 0, 0), TOLERANCE);
        const sixthContainment = cone.doContainmentTest(new Vector3Dd(0, 0, -0.5), TOLERANCE);
        const seventhContainment = cone.doContainmentTest(new Vector3Dd(0, 0, 2.5), TOLERANCE);

        // Assert
        expect(firstContainment).toBe(Geometry.INSIDE);
        // At z = 1 the radius is 0.5
        expect(secondContainment).toBe(Geometry.INSIDE);
        expect(thirdContainment).toBe(Geometry.OUTSIDE);
        expect(fourthContainment).toBe(Geometry.LIMIT);
        expect(fifthContainment).toBe(Geometry.LIMIT);
        expect(sixthContainment).toBe(Geometry.OUTSIDE);
        expect(seventhContainment).toBe(Geometry.OUTSIDE);
    });

    it("given_cylinder_when_pointsClassified_then_itBehavesAsAStraightTube", () => {
        // 1. Arrange
        const cylinder = new Cone(1, 1, 2);

        // Action
        const firstContainment = cylinder.doContainmentTest(new Vector3Dd(0.9, 0, 1.9), TOLERANCE);
        const secondContainment = cylinder.doContainmentTest(new Vector3Dd(0, 1.0, 1), TOLERANCE);
        const thirdContainment = cylinder.doContainmentTest(new Vector3Dd(0.8, 0.8, 1), TOLERANCE);

        // Assert
        expect(firstContainment).toBe(Geometry.INSIDE);
        expect(secondContainment).toBe(Geometry.LIMIT);
        expect(thirdContainment).toBe(Geometry.OUTSIDE);
    });
});
