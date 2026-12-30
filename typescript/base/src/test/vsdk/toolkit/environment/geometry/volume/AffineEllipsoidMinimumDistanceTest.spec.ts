// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistanceTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGe, expectLe } from "../../../GTestAssertions.js";
import { AffineEllipsoidMinimumDistance } from "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Double } from "java/lang/Double.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { GeometryDistanceStatus } from "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("AffineEllipsoidMinimumDistanceTest", () => {
    it("SceneProducesCertifiedTightDistances", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3, 2, 1));
        const points = [new Vector3Dd(3.2, 0, 0), new Vector3Dd(), new Vector3Dd(1, 0, 0), new Vector3Dd(2.8, 0, 0)];
        const expected = [0.2, 1, Math.sqrt(0.875), 0.2];
        const sides = [
            GeometryContainment.Outside,
            GeometryContainment.Inside,
            GeometryContainment.Inside,
            GeometryContainment.Inside,
        ];
        const side = [GeometryContainment.Boundary];
        const lower = [17];
        const upper = [23];

        for (let i = 0; i < 4; ++i) {
            const side = [GeometryContainment.Indeterminate];
            const lower = [0];
            const upper = [0];

            // Action
            const distanceStatus = body.encloseMinimumBoundaryDistance(points[i], 1e-6, side, lower, upper);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            expectEq(sides[i], side[0]!);
            expectLe(lower[0]!, expected[i] + 1e-12);
            expectGe(upper[0]!, expected[i] - 1e-12);
            expectLe(upper[0]! - lower[0]!, 1e-6);
        }

        // Action
        const containment = body.classifyPointCertified(new Vector3Dd(1, 0, 0), Math.sqrt(0.875) + 1e-7);
        const firstDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(3.2, 0, 0),
            0,
            side,
            lower,
            upper,
        );
        const secondDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(3.2, 0, 0),
            1e-30,
            side,
            lower,
            upper,
        );

        // Assert
        // The closest point to (1,0,0) is off axis; the radial direction alone
        // cannot produce a witness inside this narrow tolerance band.
        expectEq(GeometryContainment.Boundary, containment);
        expectEq(GeometryDistanceStatus.InvalidInput, firstDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, secondDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]!);
        expectDoubleEq(17, lower[0]!);
        expectDoubleEq(23, upper[0]!);
    });

    it("ShearedSceneMatchesIndependentReferences", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, -2).withVal(0, 1, 0.5).withVal(1, 2, -0.3);
        const inverse = Matrix4x4d.identityMatrix()
            .withVal(0, 0, -0.5)
            .withVal(0, 1, 0.25)
            .withVal(0, 2, 0.075)
            .withVal(1, 2, 0.3);
        const samples = [
            [0.12, 0.27, 0.31, 0.484219147169112],
            [0.65, 0.1, -0.2, 0.437976391530554],
            [1.1, 0.2, 0.3, 0.228896833955284],
            [0.1, -1.2, 0.5, 0.341598824284725],
            [0.01, 0.01, 0.01, 0.828855732290258],
            [0, 0, 0, 0.84234037196832],
        ];

        // Action
        const placementStatus = body.setAffinePlacement(forward, inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);

        for (let i = 0; i < 6; ++i) {
            // 1. Arrange
            const local = new Vector3Dd(samples[i][0], samples[i][1], samples[i][2]);
            const side = [GeometryContainment.Indeterminate];
            const lower = [0];
            const upper = [0];

            // Action
            const distanceStatus = body.encloseMinimumBoundaryDistance(
                forward.multiply(local),
                1e-5,
                side,
                lower,
                upper,
            );

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            expectLe(lower[0]!, samples[i][3] + 1e-9);
            expectGe(upper[0]!, samples[i][3] - 1e-9);
            expectLe(upper[0]! - lower[0]!, 1e-5);
        }
    });

    it("CertifiedBoundsSurvivePlacementAndRadius", () => {
        // 1. Arrange
        const sphere = new Sphere(2);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const inverseRotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, 1)
            .withVal(1, 0, -1)
            .withVal(1, 1, 0);
        const shape = Matrix4x4d.identityMatrix().withVal(0, 0, -2).withVal(0, 1, 0.5).withVal(1, 2, -0.3);
        const inverseShape = Matrix4x4d.identityMatrix()
            .withVal(0, 0, -0.5)
            .withVal(0, 1, 0.25)
            .withVal(0, 2, 0.075)
            .withVal(1, 2, 0.3);
        const samples = [
            [0.12, 0.27, 0.31, 0.484219147169112],
            [0.1, -1.2, 0.5, 0.341598824284725],
            [0, 0, 0, 0.84234037196832],
        ];
        const factors = [0.01, 1, 100];

        // Action / Assert
        for (let k = 0; k < 3; ++k) {
            const factor = factors[k];
            const forward = new Matrix4x4d()
                .translation(4, -3, 2)
                .multiply(rotation)
                .multiply(new Matrix4x4d().scale(factor, factor, factor))
                .multiply(shape);
            const inverse = inverseShape
                .multiply(new Matrix4x4d().scale(1 / factor, 1 / factor, 1 / factor))
                .multiply(inverseRotation)
                .multiply(new Matrix4x4d().translation(-4, 3, -2));
            expectEq(AffinePlacementStatus.Valid, body.setAffinePlacement(forward, inverse));
            for (let i = 0; i < 3; ++i) {
                const local = new Vector3Dd(samples[i][0] * 2, samples[i][1] * 2, samples[i][2] * 2);
                const side = [GeometryContainment.Indeterminate];
                const lower = [0];
                const upper = [0];
                expectEq(
                    GeometryDistanceStatus.Valid,
                    body.encloseMinimumBoundaryDistance(forward.multiply(local), 1e-5 * factor, side, lower, upper),
                );
                const expected = 2 * factor * samples[i][3];
                expectLe(lower[0]!, expected + 1e-9 * factor);
                expectGe(upper[0]!, expected - 1e-9 * factor);
                expectLe(upper[0]! - lower[0]!, 1e-5 * factor);
            }
        }
    });

    it("FailureAndBoundaryDoNotInventResults", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setScale(new Vector3Dd(3, 2, 1));
        const side = [GeometryContainment.Inside];
        const lower = [17];
        const upper = [23];

        // Action
        const firstDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(),
            Double.NaN,
            side,
            lower,
            upper,
        );

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, firstDistanceStatus);
        expectEq(GeometryContainment.Inside, side[0]!);
        expectDoubleEq(17, lower[0]!);
        expectDoubleEq(23, upper[0]!);

        // Action
        const secondDistanceStatus = body.encloseMinimumBoundaryDistance(
            new Vector3Dd(3, 0, 0),
            1e-8,
            side,
            lower,
            upper,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectLe(lower[0]!, 0);
        expectGe(upper[0]!, 0);
        expectLe(upper[0]!, 1e-8);
        expectEq(GeometryContainment.Indeterminate, side[0]!);

        // Action
        side[0] = GeometryContainment.Boundary;
        lower[0] = 17;
        upper[0] = 23;
        // Not ported: the cpp test switches the rounding mode with fesetround and
        // expects the certified queries to refuse it; JavaScript arithmetic is always
        // round-to-nearest, so a directed rounding mode cannot be set.
        body.setScale(new Vector3Dd(0, 1, 1));
        const thirdDistanceStatus = body.encloseMinimumBoundaryDistance(new Vector3Dd(), 1e-5, side, lower, upper);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, thirdDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]!);
        expectDoubleEq(17, lower[0]!);
        expectDoubleEq(23, upper[0]!);
    });

    it("WrongInverseHintCannotFalsifyBounds", () => {
        // 1. Arrange
        const side = [GeometryContainment.Indeterminate];
        const lower = [-1];
        const upper = [-1];

        // Action
        const firstDistanceStatus = AffineEllipsoidMinimumDistance.query(
            new Vector3Dd(3, 0, 0),
            1,
            Matrix4x4d.identityMatrix(),
            new Matrix4x4d().scale(-1, 1, 1),
            10,
            side,
            lower,
            upper,
        );

        // Assert
        // The inverse hint is deliberately wrong. It may worsen the witness, but
        // the returned enclosure is calculated from the forward matrix itself.
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectEq(GeometryContainment.Outside, side[0]!);
        expectLe(lower[0]!, 2);
        expectGe(upper[0]!, 2);
        expectLe(upper[0]! - lower[0]!, 10);

        // Action
        side[0] = GeometryContainment.Boundary;
        lower[0] = 17;
        upper[0] = 23;
        const secondDistanceStatus = AffineEllipsoidMinimumDistance.query(
            new Vector3Dd(3, 0, 0),
            1,
            Matrix4x4d.identityMatrix(),
            new Matrix4x4d().scale(-1, 1, 1),
            1e-6,
            side,
            lower,
            upper,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Indeterminate, secondDistanceStatus);
        expectEq(GeometryContainment.Boundary, side[0]!);
        expectDoubleEq(17, lower[0]!);
        expectDoubleEq(23, upper[0]!);
    });
});
