// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/AffinePlacementTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNe, expectNear, expectTrue } from "../../GTestAssertions.js";
import { AffinePlacement } from "vsdk/toolkit/environment/scene/AffinePlacement.js";
import { AffinePlacementStatus } from "vsdk/toolkit/environment/scene/AffinePlacementStatus.js";
import { Double } from "java/lang/Double.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../geometry/element/RayCrossingTestCollector.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("AffinePlacementTest", () => {
    it("ValidatesPairsAndRejectsInvalidOrInconsistentMatrices", () => {
        // 1. Arrange
        const forward = new Matrix4x4d().translation(3, -2, 1).multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5));
        const inverse = Matrix4x4d.identityMatrix()
            .withVal(0, 1, -0.5)
            .multiply(new Matrix4x4d().translation(-3, 2, -1));

        // Action
        const firstPlacementStatus = AffinePlacement.validate(forward, inverse);
        const secondPlacementStatus = AffinePlacement.validate(new Matrix4x4d().scale(0, 1, 1), new Matrix4x4d());
        const thirdPlacementStatus = AffinePlacement.validate(forward, new Matrix4x4d());
        const fourthPlacementStatus = AffinePlacement.validate(
            new Matrix4x4d().scale(1e-200, 1e-200, 1),
            new Matrix4x4d().scale(1e200, 1e200, 1),
        );
        const fifthPlacementStatus = AffinePlacement.validate(forward.withVal(3, 0, 1), inverse);
        const sixthPlacementStatus = AffinePlacement.validate(forward.withVal(0, 0, Double.POSITIVE_INFINITY), inverse);

        // Assert
        expectEq(AffinePlacementStatus.Valid, firstPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectEq(AffinePlacementStatus.Indeterminate, thirdPlacementStatus);
        expectEq(AffinePlacementStatus.Indeterminate, fourthPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, fifthPlacementStatus);
        expectEq(AffinePlacementStatus.Invalid, sixthPlacementStatus);
    });

    it("SceneCrossingsKeepParametersAndInstanceProvenance", () => {
        // 1. Arrange
        const body = new SimpleBody();
        const sphere = new Sphere(1);
        body.setGeometry(sphere);
        body.setPosition(new Vector3Dd(3, 0, 0));
        body.setScale(new Vector3Dd(-2, 1, 1));
        const ray = Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(2, 0, 0));
        let result = new RayCrossingTestCollector();

        // Action
        const support = body.emitRayCrossings(ray, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RayCrossingSupport.Supported, support);
        expectEq(2, result.roots.size());
        expectDoubleEq(1, result.roots.get(0));
        expectDoubleEq(3, result.roots.get(1));
        expectEq(sphere, result.geometries.get(0));
        expectEq(1, result.instanceCounts.get(0));
        expectEq(RayCrossingKind.Entering, result.kinds.get(0));
        expectEq(RayCrossingKind.Leaving, result.kinds.get(1));
    });

    it("ExplicitShearDrivesQueriesRenderingAndEditing", () => {
        // 1. Arrange
        const body = new SimpleBody();
        const sphere = new Sphere(1);
        body.setGeometry(sphere);
        const forward = new Matrix4x4d()
            .translation(3, 0, 0)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, 0.5))
            .multiply(new Matrix4x4d().scale(2, 1, 1));
        const inverse = new Matrix4x4d()
            .scale(0.5, 1, 1)
            .multiply(Matrix4x4d.identityMatrix().withVal(0, 1, -0.5))
            .multiply(new Matrix4x4d().translation(-3, 0, 0));
        const inversePlacementStatus = body.setAffinePlacement(forward, inverse);
        const classification = new RaySolidClassification();
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, true);
        const moved = [new Matrix4x4d()];
        const movedInverse = [new Matrix4x4d()];

        // Action
        const ray = Ray.fromAffine(
            forward.multiply(new Vector3Dd(-3, 0, 0)),
            forward.withoutTranslation().multiply(new Vector3Dd(1, 0, 0)),
        );

        // Assert
        expectEq(AffinePlacementStatus.Valid, inversePlacementStatus);
        expectFalse(body.supportsDecomposedPlacement());

        // Action
        const solidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 10), classification);
        const isHit = body.doIntersectionFirstHit(ray, hit);
        const firstContainment = body.classifyPoint(forward.multiply(new Vector3Dd()), 0);
        const secondContainment = body.classifyPoint(forward.multiply(new Vector3Dd()), 0.1);
        const before = body.getAffinePlacement();
        const secondPlacementStatus = body.setAffinePlacement(new Matrix4x4d().scale(0, 1, 1), new Matrix4x4d());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, classification.getBoundaries().size());
        expectNear(2, classification.getBoundaries().get(0)!.getT(), 1e-12);
        expectTrue(isHit);
        expectNe(null, hit.getRay());
        expectNear(2, hit.getRay()!.getT(), 1e-12);
        expectNear(1, hit.getPoint().x(), 1e-12);
        expectNear(-0.8944271909999159, hit.getNormal().x(), 1e-12);
        expectNear(0.4472135954999579, hit.getNormal().y(), 1e-12);
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Inside, secondContainment);
        expectEq(AffinePlacementStatus.Invalid, secondPlacementStatus);
        expectTrue(body.getAffinePlacement().epsilonEquals(before, 0));

        // Action
        body.setPosition(new Vector3Dd(5, 1, 0));
        const movedInversePlacementStatus = body.queryAffinePlacement(moved, movedInverse);
        body.resetAffinePlacement();

        // Assert
        expectEq(AffinePlacementStatus.Valid, movedInversePlacementStatus);
        expectNear(5, moved[0]!.multiply(new Vector3Dd()).x(), 1e-12);
        expectNear(0, movedInverse[0]!.multiply(new Vector3Dd(5, 1, 0)).length(), 1e-12);
        expectTrue(body.supportsDecomposedPlacement());
        expectTrue(body.getAffinePlacement().epsilonEquals(new Matrix4x4d(), 0));
    });
});
