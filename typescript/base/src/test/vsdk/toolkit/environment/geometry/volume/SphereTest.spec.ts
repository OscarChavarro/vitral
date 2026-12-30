// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/SphereTest.cpp
import { describe, it } from "vitest";
import {
    expectDoubleEq,
    expectEq,
    expectFalse,
    expectGt,
    expectNe,
    expectNear,
    expectTrue,
} from "../../../GTestAssertions.js";
import { Geometry } from "vsdk/toolkit/environment/geometry/Geometry.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Sphere } from "vsdk/toolkit/environment/geometry/volume/Sphere.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("SphereTest", () => {
    it("FirstHitCrossingsAndDetailUseSameParameter", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        const isHit = sphere.doIntersectionFirstHit(ray, hit);
        const crossings = new RayCrossingTestCollector();
        sphere.emitRayCrossings(ray, new RayCrossingQuery(0, 10), crossings);
        const pointerHit = sphere.doIntersectionFirstHit(ray);

        // Assert
        expectTrue(isHit);
        expectDoubleEq(1, hit.getHitDistance());
        expectDoubleEq(-1, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());
        expectNe(null, hit.getRay());
        expectDoubleEq(2, hit.getRay()!.getDirection().x());
        expectEq(2, crossings.roots.size());
        expectDoubleEq(crossings.roots.get(0), hit.getHitDistance());
        expectNe(null, pointerHit);
        expectDoubleEq(hit.getHitDistance(), pointerHit!.getT());
        expectDoubleEq(2, pointerHit!.getDirection().x());
    });

    it("InteriorExitAndClippedFarRoot", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        let ray = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(2, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        const isFirstHit = sphere.doIntersectionFirstHit(ray, hit);
        ray = ray.withOrigin(new Vector3Dd(-3, 0, 0));

        // Assert
        expectTrue(isFirstHit);
        expectDoubleEq(0.5, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());

        // Action
        const isSecondHit = sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(1.25, 2), hit);

        // Assert
        expectTrue(isSecondHit);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(1, hit.getPoint().x());

        // Action
        const isThirdHit = sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(1.25, 1.75), hit);
        const isFourthHit = sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(2, 2), null);
        const isFifthHit = sphere.doIntersectionFirstHit(ray, new RayCrossingQuery(3, 2), hit);

        // Assert
        expectFalse(isThirdHit);
        expectTrue(isFourthHit);
        expectFalse(isFifthHit);
    });

    it("TangencyAndDistanceOnly", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        let ray = Ray.fromAffine(new Vector3Dd(-2, 1, 0), new Vector3Dd(1, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_NONE, false);

        // Action
        const isFirstHit = sphere.doIntersectionFirstHit(ray, hit);
        ray = ray.withDirection(new Vector3Dd());

        // Assert
        expectTrue(isFirstHit);
        expectDoubleEq(2, hit.getHitDistance());
        expectEq(null, hit.getRay());

        // Action
        const isSecondHit = sphere.doIntersectionFirstHit(ray, hit);
        const oblique = new Sphere(Math.sqrt(5.0));
        ray = Ray.fromAffine(new Vector3Dd(-6, -3, 0), new Vector3Dd(2, 1, 0));
        const isObliqueHit = oblique.doIntersectionFirstHit(ray, hit);

        // Assert
        expectFalse(isSecondHit);
        expectTrue(isObliqueHit);
        expectNear(2, hit.getHitDistance(), 1e-12);
    });

    it("SceneFastPathAndDetailAgreeForAffineRay", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10, 0, 0));
        let ray = Ray.fromAffine(new Vector3Dd(7, 0, 0), new Vector3Dd(2, 0, 0));
        const distance = new RayHit(RayHit.DETAIL_NONE, false);
        const detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        const isFirstHit = body.doIntersectionFirstHit(ray, distance);
        const isSecondHit = body.doIntersectionFirstHit(ray, detail);
        ray = ray.withOrigin(new Vector3Dd(10, 0, 0));

        // Assert
        expectTrue(isFirstHit);
        expectTrue(isSecondHit);
        expectDoubleEq(1, distance.getHitDistance());
        expectDoubleEq(distance.getHitDistance(), detail.getHitDistance());
        expectDoubleEq(9, detail.getPoint().x());
        expectDoubleEq(-1, detail.getNormal().x());
        expectNe(null, detail.getRay());
        expectDoubleEq(2, detail.getRay()!.getDirection().x());

        // Action
        const isThirdHit = body.doIntersectionFirstHit(ray, distance);
        const isFourthHit = body.doIntersectionFirstHit(ray, detail);

        // Assert
        expectTrue(isThirdHit);
        expectTrue(isFourthHit);
        expectDoubleEq(0.5, distance.getHitDistance());
        expectDoubleEq(distance.getHitDistance(), detail.getHitDistance());
        expectDoubleEq(11, detail.getPoint().x());
    });

    it("NegativeNonuniformScalePreservesWorldParameter", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        body.setPosition(new Vector3Dd(10, 0, 0));
        body.setScale(new Vector3Dd(-2, 3, 1));
        let ray = Ray.fromAffine(new Vector3Dd(4, 0, 0), new Vector3Dd(2, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL);

        // Action
        const isFirstHit = body.doIntersectionFirstHit(ray, hit);
        ray = ray.withOrigin(new Vector3Dd(10, 0, 0));

        // Assert
        expectTrue(isFirstHit);
        expectDoubleEq(2, hit.getHitDistance());
        expectDoubleEq(8, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());
        expectNe(null, hit.getRay());
        expectDoubleEq(2, hit.getRay()!.getDirection().x());

        // Action
        const isSecondHit = body.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(isSecondHit);
        expectDoubleEq(1, hit.getHitDistance());
        expectDoubleEq(12, hit.getPoint().x());
        expectDoubleEq(1, hit.getNormal().x());
    });

    it("InwardShadowBiasFindsTheAnalyticExit", () => {
        // 1. Arrange
        const sphere = new Sphere(1);
        const body = new SimpleBody();
        body.setGeometryReference(sphere);
        const surfacePoint = new Vector3Dd(1, 0, 0);
        const lightDirection = new Vector3Dd(-0.1, 1, 0).normalized();
        const bias = 1e-6;
        const shadowRay = Ray.fromAffine(surfacePoint.add(lightDirection.multiply(bias)), lightDirection);
        const hit = new RayHit(RayHit.DETAIL_NONE, false);
        // On the unit sphere, the other chord endpoint lies at -2*(p dot d).
        const expectedExit = -2 * surfacePoint.dotProduct(lightDirection) - bias;

        // Action
        const containment = sphere.doContainmentTest(shadowRay.getOrigin(), 0);
        const isHit = body.doIntersectionFirstHit(shadowRay, hit);

        // Assert
        expectEq(Geometry.INSIDE, containment);
        expectTrue(isHit);
        expectNear(expectedExit, hit.getHitDistance(), 1e-12);
        expectGt(hit.getHitDistance(), bias);
    });

    it("RequestedAndAvailableAreDistinctAndResettable", () => {
        // 1. Arrange
        let ray = Ray.fromAffine(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, -1));
        const hit = new RayHit(RayHit.DETAIL_ALL);
        const copied = new RayHit();

        // Action
        const sphere = new Sphere(1);

        // Assert
        expectFalse(hit.isDetailAvailabilityKnown());

        // Action
        const isHit = sphere.doIntersectionFirstHit(ray, hit);

        // Assert
        expectTrue(isHit);
        expectTrue(hit.isDetailAvailabilityKnown());
        expectEq(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, hit.getAvailableDetailMask());
        expectEq(RayHit.DETAIL_ALL, hit.getRequiredDetailMask());

        // Action
        copied.clone(hit);

        // Assert
        expectTrue(copied.isDetailAvailabilityKnown());
        expectEq(hit.getAvailableDetailMask(), copied.getAvailableDetailMask());

        // Action
        hit.resetForDistanceOnly();

        // Assert
        expectFalse(hit.isDetailAvailabilityKnown());
        expectEq(RayHit.DETAIL_NONE, hit.getAvailableDetailMask());
        expectTrue(copied.isDetailAvailabilityKnown());
    });

    /** The hit of a ray from outside along -direction with the unit sphere, asking for its UV */
    function sphereHitToward(direction: Vector3Dd): RayHit {
        const sphere = new Sphere(1.0);
        const hit = new RayHit(RayHit.DETAIL_UV, false);
        expectTrue(
            sphere.doIntersectionFirstHit(Ray.fromAffine(direction.multiply(5.0), direction.multiply(-1.0)), hit),
        );
        return hit;
    }

    /** u (taken modulo 1) and v of that hit */
    function sphereUvToward(direction: Vector3Dd, u: number[], v: number[]): void {
        const hit = sphereHitToward(direction);
        expectNe(0, hit.getAvailableDetailMask() & RayHit.DETAIL_UV);
        u[0] = hit.getU() - Math.floor(hit.getU());
        v[0] = hit.getV();
    }

    /** u grows counterclockwise about +Z from the +X meridian, also on the meridian x = 0 and near it */
    it("TextureLongitudeIsContinuousAcrossTheYMeridian", () => {
        const expected = [
            [1, 0, 0, 0.0],
            [0, 1, 0, 0.25],
            [-1, 0, 0, 0.5],
            [0, -1, 0, 0.75],
        ];
        for (let i = 0; i < 4; i++) {
            const u = [0.0];
            const v = [0.0];
            const e = expected[i]!;
            sphereUvToward(new Vector3Dd(e[0]!, e[1]!, e[2]!), u, v);
            expectNear(e[3]!, u[0]!, 1e-12, "axis " + i);
            expectNear(0.5, v[0]!, 1e-12, "axis " + i);
        }
        // Inside the old [0, EPSILON] strip of x, on both sides of +Y and -Y
        const xs = [1e-14, 0.0, -1e-14];
        for (const x of xs) {
            const u = [0.0];
            const v = [0.0];
            sphereUvToward(new Vector3Dd(x, 1, 0).normalized(), u, v);
            expectNear(0.25, u[0]!, 1e-9, "x " + x);
            sphereUvToward(new Vector3Dd(x, -1, 0).normalized(), u, v);
            expectNear(0.75, u[0]!, 1e-9, "x " + x);
        }
    });

    /** The poles have no longitude: their UV is not available */
    it("PolesHaveNoTextureCoordinates", () => {
        expectEq(0, sphereHitToward(new Vector3Dd(0, 0, 1)).getAvailableDetailMask() & RayHit.DETAIL_UV);
        expectEq(0, sphereHitToward(new Vector3Dd(0, 0, -1)).getAvailableDetailMask() & RayHit.DETAIL_UV);
    });
});
