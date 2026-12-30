// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectGe, expectGt, expectLe, expectNear } from "../../../GTestAssertions.js";
import { AffineEllipsoidDistance } from "vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Double } from "java/lang/Double.js";
import { GeometryDistanceStatus } from "vsdk/toolkit/environment/geometry/element/GeometryDistanceStatus.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { OrthogonalEllipsoidDistance } from "vsdk/toolkit/environment/geometry/volume/OrthogonalEllipsoidDistance.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("AffineEllipsoidDistanceTest", () => {
    it("OrthogonalAxesCoverExteriorInteriorAndHardCase", () => {
        // 1. Arrange
        const forward = new Matrix4x4d().translation(5, -2, 3).multiply(new Matrix4x4d().scale(-3, 2, 1));
        const distance = [-1];
        const error = [-1];
        const shear = Matrix4x4d.identityMatrix().withVal(0, 1, 0.5);

        // Action
        const firstDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(5, -2, 3),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(1, distance[0]!, 1e-10);

        // Action
        const secondDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(1.8, -2, 3),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.2, distance[0]!, 1e-10);

        // Action
        const thirdDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(4, -2, 3),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, thirdDistanceStatus);
        expectNear(Math.sqrt(0.875), distance[0]!, 1e-10);
        expectGt(error[0]!, 0);

        // Action
        const shearDistanceStatus = OrthogonalEllipsoidDistance.query(new Vector3Dd(), 1, shear, distance, error);
        const fifthDistanceStatus = OrthogonalEllipsoidDistance.query(new Vector3Dd(), 0, forward, distance, error);
        const sixthDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(),
            1,
            new Matrix4x4d().scale(1e-9, 1, 1),
            distance,
            error,
        );
        // A nonzero column whose squared norm underflows is ill-conditioned,
        // not a proven singular input.
        distance[0] = 17;
        error[0] = 23;
        const seventhDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(),
            1,
            new Matrix4x4d().scale(1e-300, 1, 1),
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, shearDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fifthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, sixthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, seventhDistanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);
    });

    it("ObliqueNormalOffsetsGiveWorldDistance", () => {
        // 1. Arrange
        const forward = new Matrix4x4d().scale(3, 2, 1);
        const surface = new Vector3Dd(1.8, 1.6, 0);
        const normal = new Vector3Dd(1, 2, 0).multiply(1 / Math.sqrt(5.0));
        const distance = [0];
        const error = [0];

        // Action
        const firstDistanceStatus = OrthogonalEllipsoidDistance.query(
            surface.add(normal.multiply(0.2)),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0]!, 1e-9);

        // Action
        const secondDistanceStatus = OrthogonalEllipsoidDistance.query(
            surface.subtract(normal.multiply(0.05)),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.05, distance[0]!, 1e-9);
    });

    it("DistancesAgreeWithIndependentSurfaceSampling", () => {
        // 1. Arrange
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const forward = new Matrix4x4d()
            .translation(4, -3, 2)
            .multiply(rotation)
            .multiply(new Matrix4x4d().scale(-3, 2, 1));
        const localPoints = [
            new Vector3Dd(),
            new Vector3Dd(0.1, 0.3, 0.2),
            new Vector3Dd(-0.7, 0.1, 0),
            new Vector3Dd(0.6, 0.7, 0.1),
            new Vector3Dd(1.4, 0.3, 0.5),
            new Vector3Dd(-0.5, -1.2, 0.3),
        ];

        for (let index = 0; index < 6; ++index) {
            const point = forward.multiply(localPoints[index]);
            let sampled = Double.MAX_VALUE;
            for (let latitude = 0; latitude <= 180; ++latitude) {
                const theta = (Math.PI * latitude) / 180;
                for (let longitude = 0; longitude < 360; ++longitude) {
                    const phi = (2 * Math.PI * longitude) / 360;
                    const unit = new Vector3Dd(
                        Math.sin(theta) * Math.cos(phi),
                        Math.sin(theta) * Math.sin(phi),
                        Math.cos(theta),
                    );
                    const candidate = forward.multiply(unit).subtract(point).length();
                    if (candidate < sampled) sampled = candidate;
                }
            }
            const distance = [0];
            const error = [0];

            // Action
            const distanceStatus = OrthogonalEllipsoidDistance.query(point, 1, forward, distance, error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            // The Frobenius norm is below 3.75; the two angular half-steps
            // sum to pi/180, so 0.07 bounds the surface sampling error[0]!.
            expectLe(distance[0]!, sampled + error[0]!);
            expectGe(distance[0]!, sampled - 0.07 - error[0]!);
        }
    });

    it("RepeatedAxesRotationRadiusAndFailureAreExplicit", () => {
        // 1. Arrange
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const forward = new Matrix4x4d()
            .translation(4, 2, -3)
            .multiply(rotation)
            .multiply(new Matrix4x4d().scale(-2, 2, 1));
        const distance = [-1];
        const error = [-1];
        const endpoint = forward.multiply(new Vector3Dd(2, 0, 0));

        // Action
        const firstDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(4, 2, -3),
            2,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(2, distance[0]!, 1e-10);

        // Action
        const endpointDistanceStatus = OrthogonalEllipsoidDistance.query(endpoint, 2, forward, distance, error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, endpointDistanceStatus);
        expectNear(0, distance[0]!, 1e-10);

        // Action
        distance[0] = 17;
        error[0] = 23;
        const thirdDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(),
            2,
            Matrix4x4d.identityMatrix().withVal(0, 1, 0.3),
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, thirdDistanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);

        // Action
        const fourthDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(Double.NaN, 0, 0),
            2,
            forward,
            distance,
            error,
        );
        const fifthDistanceStatus = OrthogonalEllipsoidDistance.query(
            new Vector3Dd(),
            2,
            new Matrix4x4d().scale(0, 1, 1),
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, fourthDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fifthDistanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);
    });

    it("ShearSupportsExactNormalOffsetsAndCenter", () => {
        // 1. Arrange
        const forward = new Matrix4x4d()
            .translation(3, -2, 1)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 0, 2).withVal(0, 1, 0.5));
        const surface = forward.multiply(new Vector3Dd(0.6, 0.8, 0));
        const n = new Vector3Dd(0.3, 0.65, 0);
        const normal = n.multiply(1 / n.length());
        const distance = [0];
        const error = [0];
        const witness = [new Vector3Dd()];

        // Action
        const firstDistanceStatus = AffineEllipsoidDistance.query(
            surface.add(normal.multiply(0.2)),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0]!, 1e-9);

        // Action
        const secondDistanceStatus = AffineEllipsoidDistance.query(
            surface.subtract(normal.multiply(0.05)),
            1,
            forward,
            distance,
            error,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, secondDistanceStatus);
        expectNear(0.05, distance[0]!, 1e-9);

        // Action
        const thirdDistanceStatus = AffineEllipsoidDistance.query(new Vector3Dd(3, -2, 1), 1, forward, distance, error);

        // Assert
        expectEq(GeometryDistanceStatus.Valid, thirdDistanceStatus);
        expectNear(Math.sqrt((5.25 - Math.sqrt(11.5625)) / 2), distance[0]!, 1e-9);

        // Action
        const witnessDistanceStatus = AffineEllipsoidDistance.queryWithWitness(
            surface.add(normal.multiply(0.2)),
            1,
            forward,
            distance,
            error,
            witness,
        );

        // Assert
        expectEq(GeometryDistanceStatus.Valid, witnessDistanceStatus);
        expectNear(0, witness[0]!.subtract(surface).length(), 1e-9);
    });

    it("ShearedNearSingularityDoesNotInventDistance", () => {
        // 1. Arrange
        const forward = Matrix4x4d.identityMatrix().withVal(0, 1, 1).withVal(1, 1, 1e-8);
        const distance = [17];
        const error = [23];

        // Action
        const distanceStatus = AffineEllipsoidDistance.query(new Vector3Dd(), 1, forward, distance, error);

        // Assert
        expectEq(GeometryDistanceStatus.Indeterminate, distanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);
    });

    it("SceneBodyExposesAffineDistanceAndFailures", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const forward = new Matrix4x4d()
            .translation(3, -2, 1)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 0, 2).withVal(0, 1, 0.5));
        const inverse = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0.5)
            .withVal(0, 1, -0.25)
            .multiply(new Matrix4x4d().translation(-3, 2, -1));
        const placementStatus = body.setAffinePlacement(forward, inverse);
        const n = new Vector3Dd(0.3, 0.65, 0);
        const point = forward.multiply(new Vector3Dd(0.6, 0.8, 0)).add(n.multiply(0.2 / n.length()));
        const distance = [0];
        const error = [0];

        // Action
        const firstDistanceStatus = body.estimateBoundaryDistance(point, distance, error);
        const box = new Box(1, 1, 1);
        body.setGeometryReference(box);

        // Assert
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectEq(GeometryDistanceStatus.Valid, firstDistanceStatus);
        expectNear(0.2, distance[0]!, 1e-9);
        expectGt(error[0]!, 0);

        // Action
        distance[0] = 17;
        error[0] = 23;
        const secondDistanceStatus = body.estimateBoundaryDistance(point, distance, error);

        // Assert
        expectEq(GeometryDistanceStatus.Unsupported, secondDistanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);

        // Action
        const thirdDistanceStatus = body.estimateBoundaryDistance(new Vector3Dd(Double.NaN, 0, 0), distance, error);
        body.setGeometryReference(sphere);
        body.resetAffinePlacement();
        body.setScale(new Vector3Dd(0, 1, 1));
        const fourthDistanceStatus = body.estimateBoundaryDistance(point, distance, error);
        body.setScale(new Vector3Dd(1e-12, 1, 1));
        const fifthDistanceStatus = body.estimateBoundaryDistance(point, distance, error);

        // Assert
        expectEq(GeometryDistanceStatus.InvalidInput, thirdDistanceStatus);
        expectEq(GeometryDistanceStatus.InvalidInput, fourthDistanceStatus);
        expectEq(GeometryDistanceStatus.Indeterminate, fifthDistanceStatus);
        expectDoubleEq(17, distance[0]!);
        expectDoubleEq(23, error[0]!);
    });

    it("ShearedDistanceAgreesWithIndependentSurfaceSampling", () => {
        // 1. Arrange
        const forward = new Matrix4x4d()
            .translation(1, -3, 2)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 0, -2).withVal(0, 1, 0.5).withVal(1, 2, -0.3));
        const samples = [
            new Vector3Dd(),
            new Vector3Dd(0.1, 0.3, 0.2),
            new Vector3Dd(-0.7, 0.1, 0),
            new Vector3Dd(0.6, 0.7, 0.1),
            new Vector3Dd(1.4, 0.3, 0.5),
            new Vector3Dd(-0.5, -1.2, 0.3),
        ];

        for (let index = 0; index < 6; ++index) {
            const point = forward.multiply(samples[index]);
            let sampled = Double.MAX_VALUE;
            for (let latitude = 0; latitude <= 180; ++latitude) {
                const theta = (Math.PI * latitude) / 180;
                for (let longitude = 0; longitude < 360; ++longitude) {
                    const phi = (2 * Math.PI * longitude) / 360;
                    const unit = new Vector3Dd(
                        Math.sin(theta) * Math.cos(phi),
                        Math.sin(theta) * Math.sin(phi),
                        Math.cos(theta),
                    );
                    const candidate = forward.multiply(unit).subtract(point).length();
                    if (candidate < sampled) sampled = candidate;
                }
            }
            const distance = [0];
            const error = [0];

            // Action
            const distanceStatus = AffineEllipsoidDistance.query(point, 1, forward, distance, error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            // ||A||_F < 2.6 and the sum of angular half-steps is pi/180.
            expectLe(distance[0]!, sampled + error[0]!);
            expectGe(distance[0]!, sampled - 0.05 - error[0]!);
        }
    });

    it("ShearedDistanceMatchesIndependentConstrainedMinimization", () => {
        // 1. Arrange
        const forward = Matrix4x4d.identityMatrix().withVal(0, 0, -2).withVal(0, 1, 0.5).withVal(1, 2, -0.3);
        // Generated by generate_ellipsoid_distance_reference.py: independent
        // constrained SLSQP with eight surface seeds, keeping the smallest value.
        const samples = [
            [0.12, 0.27, 0.31, 0.484219147169112],
            [0.65, 0.1, -0.2, 0.437976391530554],
            [0.21, -0.72, 0.35, 0.200937270429387],
            [0.35, 0.55, 0.15, 0.293307568130137],
            [1.1, 0.2, 0.3, 0.228896833955284],
            [-1.1, 0.8, 0.4, 0.717026711154501],
            [0.1, -1.2, 0.5, 0.341598824284725],
            [0.3, 0.2, 1.5, 0.529526975338513],
            [-0.9, -0.4, -0.3, 0.0336629761551959],
            [0.01, 0.01, 0.01, 0.828855732290258],
            [0, 0, 0, 0.84234037196832],
            [1.5, -1.4, 0.9, 2.19701576003708],
        ];

        for (let i = 0; i < 12; ++i) {
            const point = forward.multiply(new Vector3Dd(samples[i][0], samples[i][1], samples[i][2]));
            const distance = [0];
            const error = [0];

            // Action
            const distanceStatus = AffineEllipsoidDistance.query(point, 1, forward, distance, error);

            // Assert
            expectEq(GeometryDistanceStatus.Valid, distanceStatus);
            expectNear(samples[i][3], distance[0]!, 5e-7);
            expectLe(Math.abs(samples[i][3] - distance[0]!), error[0]! + 5e-12);
        }
    });

    it("NumericalReferenceSurvivesRotationTranslationAndScale", () => {
        // 1. Arrange
        const rotation = Matrix4x4d.identityMatrix()
            .withVal(0, 0, 0)
            .withVal(0, 1, -1)
            .withVal(1, 0, 1)
            .withVal(1, 1, 0);
        const shape = Matrix4x4d.identityMatrix().withVal(0, 0, -2).withVal(0, 1, 0.5).withVal(1, 2, -0.3);
        const samples = [
            [0.12, 0.27, 0.31, 0.484219147169112],
            [0.1, -1.2, 0.5, 0.341598824284725],
            [0.01, 0.01, 0.01, 0.828855732290258],
            [-0.9, -0.4, -0.3, 0.0336629761551959],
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
            for (let i = 0; i < 4; ++i) {
                const point = forward.multiply(new Vector3Dd(samples[i][0], samples[i][1], samples[i][2]));
                const distance = [0];
                const error = [0];
                expectEq(
                    GeometryDistanceStatus.Valid,
                    AffineEllipsoidDistance.query(point, 1, forward, distance, error),
                );
                expectNear(samples[i][3] * factor, distance[0]!, 5e-7 * factor);
            }
        }
    });
});
