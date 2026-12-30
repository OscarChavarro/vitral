// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/element/RaySolidClassificationTest.cpp
import { describe, expect, it } from "vitest";
import { Double } from "java/lang/Double.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { RayCrossingTestCollector } from "./RayCrossingTestCollector.js";

describe("RaySolidClassificationTest", () => {
    it("NonunitRayAndClippedInterior", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const result = new RaySolidClassification();

        // Action
        const firstSolidStatus = sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);

        // Assert
        expect(firstSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(result.getBoundaries().size()).toBe(2);
        expect(result.getBoundaries().get(0).getT()).toBe(1);
        expect(result.getBoundaries().get(1).getT()).toBe(2);
        expect(result.getBoundaries().get(0).getGeometry()).toBe(sphere);
        expect(result.getBoundaries().get(0).isNormalReversed()).toBe(false);
        expect(result.getInsideSegments().size()).toBe(3);
        expect(result.getInsideSegments().get(0)).toBe(false);
        expect(result.getInsideSegments().get(1)).toBe(true);
        expect(result.getInsideSegments().get(2)).toBe(false);

        // Action
        const secondSolidStatus = sphere.classifyRay(ray, new RayCrossingQuery(1.25, 1.75), result);

        // Assert
        expect(secondSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getInsideSegments().size()).toBe(1);
        expect(result.getInsideSegments().get(0)).toBe(true);
    });

    it("InteriorStartAndEndpointLimitingStates", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        let ray = Ray.fromAffine(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0));
        const result = new RaySolidClassification();

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0, 2), result);
        ray = ray.withOrigin(new Vector3Dd(-3, 0, 0));

        // Assert
        expect(result.getBoundaries().size()).toBe(1);
        expect(result.getBoundaries().get(0).getT()).toBe(0.5);
        expect(result.getInsideSegments().size()).toBe(2);
        expect(result.getInsideSegments().get(0)).toBe(true);
        expect(result.getInsideSegments().get(1)).toBe(false);

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(1, 2), result);

        // Assert
        expect(result.getBoundaries().size()).toBe(2);
        expect(result.getInsideSegments().size()).toBe(3);
        expect(result.getInsideSegments().get(0)).toBe(false);
        expect(result.getInsideSegments().get(1)).toBe(true);
        expect(result.getInsideSegments().get(2)).toBe(false);

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(2, 3), result);

        // Assert
        expect(result.getBoundaries().size()).toBe(1);
        expect(result.getBoundaries().get(0).getT()).toBe(2);
        expect(result.getInsideSegments().size()).toBe(2);
        expect(result.getInsideSegments().get(0)).toBe(true);
        expect(result.getInsideSegments().get(1)).toBe(false);
    });

    it("TangencyIsASurfaceEventButNotAnInterior", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ray = new Ray(new Vector3Dd(-2, 1, 0), new Vector3Dd(1, 0, 0));
        const crossings = new RayCrossingTestCollector();
        sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 4), crossings);
        const result = new RaySolidClassification();

        // Action
        const solidStatus = sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);

        // Assert
        expect(crossings.roots.size()).toBe(1);
        expect(crossings.kinds.get(0)).toBe(RayCrossingKind.Tangent);
        expect(solidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getInsideSegments().size()).toBe(1);
        expect(result.getInsideSegments().get(0)).toBe(false);
    });

    it("MissAndUnboundedInterval", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const result = new RaySolidClassification();
        let ray = new Ray(new Vector3Dd(-3, 2, 0), new Vector3Dd(1, 0, 0));
        const inf = Double.POSITIVE_INFINITY;

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);
        ray = ray.withOrigin(new Vector3Dd(-3, 0, 0));

        // Assert
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getInsideSegments().size()).toBe(1);
        expect(result.getInsideSegments().get(0)).toBe(false);

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(-inf, inf), result);

        // Assert
        expect(result.getBoundaries().size()).toBe(2);
        expect(result.getBoundaries().get(0).getT()).toBe(2);
        expect(result.getBoundaries().get(1).getT()).toBe(4);
        expect(result.getInsideSegments().size()).toBe(3);
        expect(result.getInsideSegments().get(0)).toBe(false);
        expect(result.getInsideSegments().get(1)).toBe(true);
        expect(result.getInsideSegments().get(2)).toBe(false);
    });

    it("InvalidUnsupportedAndIndeterminateClearReusedResult", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const unsupported = new Torus(2, 1);
        let ray = new Ray(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
        const result = new RaySolidClassification();
        const invalidQueries = [
            new RayCrossingQuery(4, 0),
            new RayCrossingQuery(1, 1),
            new RayCrossingQuery(0, 4, 0.001),
            new RayCrossingQuery(0, 4, 0, 0.001),
            new RayCrossingQuery(Double.NaN, 4),
        ];

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);
        const unsupportedSolidStatus = unsupported.classifyRay(ray, new RayCrossingQuery(0, 4), result);

        // Assert
        expect(unsupportedSolidStatus).toBe(RaySolidQueryStatus.Unsupported);
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getInsideSegments().isEmpty()).toBe(true);

        for (const query of invalidQueries) {
            // Action
            sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);
            const solidStatus = sphere.classifyRay(ray, query, result);

            // Assert
            expect(solidStatus).toBe(RaySolidQueryStatus.InvalidInput);
            expect(result.getBoundaries().isEmpty()).toBe(true);
            expect(result.getInsideSegments().isEmpty()).toBe(true);
        }

        // Action
        ray = ray.withDirection(new Vector3Dd(0, 0, 0));
        const secondSolidStatus = sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);
        ray = ray.withDirection(new Vector3Dd(1e300, 0, 0));
        const thirdSolidStatus = sphere.classifyRay(ray, new RayCrossingQuery(0, 4), result);

        // Assert
        expect(secondSolidStatus).toBe(RaySolidQueryStatus.InvalidInput);
        expect(thirdSolidStatus).toBe(RaySolidQueryStatus.Indeterminate);
        expect(result.getInsideSegments().isEmpty()).toBe(true);
    });

    it("UnrepresentableRadiusIsNotReportedAsEmpty", () => {
        // 1. Arrange
        const tiny = new Sphere(1e-300);
        const ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));
        const result = new RaySolidClassification();

        // Action
        const solidStatus = tiny.classifyRay(ray, new RayCrossingQuery(-1e-301, 1e-301), result);

        // Assert
        expect(solidStatus).toBe(RaySolidQueryStatus.Indeterminate);
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getInsideSegments().isEmpty()).toBe(true);
    });

    // The C++ storage-pointer checks (data() identity after clear) have no
    // TypeScript counterpart; the list identity is checked instead.
    it("NativeListsRetainCapacityAndCopiesAreIndependent", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ray = new Ray(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
        const result = new RaySolidClassification();
        const assigned = new RaySolidClassification();

        // Action
        sphere.classifyRay(ray, new RayCrossingQuery(0, 5), result);
        const boundaryStorage = result.getBoundaries();
        const segmentStorage = result.getInsideSegments();
        const copied = new RaySolidClassification(result);

        // Assert
        expect(result.getBoundaries().size()).toBe(2);

        // Action
        assigned.assign(result);
        sphere.classifyRay(ray, new RayCrossingQuery(2.5, 3.5), result);

        // Assert
        expect(result.getBoundaries().isEmpty()).toBe(true);
        expect(result.getBoundaries()).toBe(boundaryStorage);
        expect(result.getInsideSegments()).toBe(segmentStorage);
        expect(copied.getBoundaries().size()).toBe(2);
        expect(assigned.getBoundaries().size()).toBe(2);

        // Action
        copied.getBoundaries().get(0).setT(99);

        // Assert
        expect(assigned.getBoundaries().get(0).getT()).toBe(2);
        expect(copied.getInsideSegments().size()).toBe(3);
        expect(result.getInsideSegments().size()).toBe(1);
        expect(result.getInsideSegments().get(0)).toBe(true);
    });

    it("JavaDoubleClassifiesSpecialValues", () => {
        // Action
        const isFirstNaN = Double.isNaN(Double.NaN);
        const isFirstFinite = Double.isFinite(Double.NaN);
        const isSecondFinite = Double.isFinite(Double.POSITIVE_INFINITY);
        const isThirdFinite = Double.isFinite(Double.NEGATIVE_INFINITY);
        const isFourthFinite = Double.isFinite(Double.MAX_VALUE);
        const isFifthFinite = Double.isFinite(Double.MIN_VALUE);
        const isSecondNaN = Double.isNaN(0);

        // Assert
        expect(isFirstNaN).toBe(true);
        expect(isFirstFinite).toBe(false);
        expect(isSecondFinite).toBe(false);
        expect(isThirdFinite).toBe(false);
        expect(isFourthFinite).toBe(true);
        expect(isFifthFinite).toBe(true);
        expect(isSecondNaN).toBe(false);
    });
});
