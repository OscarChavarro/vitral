// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/surface/InfinitePlaneTest.cpp
import { describe, expect, it } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";

const DETAIL_POINT_NORMAL = RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL;

describe("InfinitePlaneTest", () => {
    it("SurfaceQueryPreservesAffineParameterAndDetail", () => {
        // 1. Arrange
        const plane = new InfinitePlane(2, 0, 0, -2);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const crossings = new RayCrossingTestCollector();
        const hit = new RayHit(DETAIL_POINT_NORMAL, false);
        const boundary = new RayBoundary();
        const solid = new RaySolidClassification();

        // Action
        const support = plane.emitRayCrossings(ray, new RayCrossingQuery(0, 4), crossings);
        const boundaryHitStatus = plane.queryFirstHit(ray, new RayCrossingQuery(2, 2), hit, boundary);

        // Assert
        expect(support).toBe(RayCrossingSupport.Supported);
        expect(crossings.roots.size()).toBe(1);
        expect(crossings.roots.get(0)).toBe(2);
        expect(crossings.kinds.get(0)).toBe(RayCrossingKind.Unclassified);
        expect(crossings.geometries.get(0)).toBe(plane);
        expect(boundaryHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(hit.getHitDistance()).toBe(2);
        expect(hit.getPoint().x()).toBe(1);
        expect(hit.getNormal().x()).toBe(1);
        expect(boundary.getGeometry()).toBe(plane);
        expect(hit.getAvailableDetailMask()).toBe(DETAIL_POINT_NORMAL);

        // Action
        const secondHitStatus = plane.queryFirstHit(ray, new RayCrossingQuery(0, 1), hit);
        const solidStatus = plane.classifyRay(ray, new RayCrossingQuery(0, 4), solid);
        const containment = plane.classifyPoint(new Vector3Dd(), 0);

        // Assert
        expect(secondHitStatus).toBe(RayFirstHitStatus.Miss);
        expect(hit.hasHitDistance()).toBe(false);
        expect(solidStatus).toBe(RaySolidQueryStatus.Unsupported);
        expect(containment).toBe(GeometryContainment.Unsupported);
    });

    it("ParallelCoincidentDegenerateAndBoundsAreExplicit", () => {
        // 1. Arrange
        const plane = new InfinitePlane(1, 0, 0, 0);
        const events = new RayCrossingTestCollector();
        const parallel = Ray.fromAffine(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0));
        const coincident = Ray.fromAffine(new Vector3Dd(), new Vector3Dd(0, 1, 0));
        const depth = [0];

        // Action
        const parallelSupport = plane.emitRayCrossings(parallel, new RayCrossingQuery(0, 4), events);

        // Assert
        expect(parallelSupport).toBe(RayCrossingSupport.Supported);
        expect(events.roots.isEmpty()).toBe(true);

        // Action
        const coincidentSupport = plane.emitRayCrossings(coincident, new RayCrossingQuery(0, 4), events);
        const invalid = new InfinitePlane(0, 0, 0, 1);
        const invalidHitStatus = invalid.queryFirstHit(parallel, new RayCrossingQuery(0, 4), null);
        const tiny = new InfinitePlane(1e-200, 0, 0, 0);
        const tinyHitStatus = tiny.queryFirstHit(parallel, new RayCrossingQuery(0, 4), null);
        const shallow = new InfinitePlane(1e-100, 0, 0, 1);
        const shallowHitStatus = shallow.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1e-250, 1, 0)),
            new RayCrossingQuery(0, 4),
            null,
        );
        const bounds = new GeometryBounds();
        plane.getBounds(bounds);

        // Assert
        expect(coincidentSupport).toBe(RayCrossingSupport.Indeterminate);
        expect(invalidHitStatus).toBe(RayFirstHitStatus.InvalidInput);
        expect(tinyHitStatus).toBe(RayFirstHitStatus.Indeterminate);
        expect(shallowHitStatus).toBe(RayFirstHitStatus.Indeterminate);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Unbounded);

        // Action
        invalid.getBounds(bounds);
        const copy = plane.copyGeometry();

        // Assert
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Indeterminate);
        expect(copy).not.toBeNull();

        // Action
        plane.setD(-5);
        const fourthHitStatus = copy!.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(-2, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(2, 2),
            null,
        );
        const fifthHitStatus = InfinitePlane.intersectionDepth(0.001, 0.0005, 0.001, 0, 10, false, depth);
        const sixthHitStatus = InfinitePlane.intersectionDepth(0.001, 0.001, 0.001, 0, 10, false, depth);

        // Assert
        expect(fourthHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(fifthHitStatus).toBe(RayFirstHitStatus.Miss);
        expect(sixthHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(depth[0]).toBe(1);
    });
});
