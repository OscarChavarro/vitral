// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpaceTest.cpp
import { describe, expect, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { GeometryQueryWorkspace } from "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.js";
import { PlanarHalfSpace } from "vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RayInstanceStep } from "vsdk/toolkit/environment/geometry/element/RayInstanceStep.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

const DETAIL_POINT_NORMAL = RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL;

describe("PlanarHalfSpaceTest", () => {
    it("ReflectedInstanceKeepsBoundaryAndInterior", () => {
        // 1. Arrange
        const half = new PlanarHalfSpace(1, 0, 0, -1);
        const body = new SimpleBody();
        body.setGeometryReference(half);
        body.setScale(new Vector3Dd(-2, 3, 1));
        const ray = Ray.fromAffine(new Vector3Dd(-4, 0, 0), new Vector3Dd(1, 0, 0));
        const workspace = new GeometryQueryWorkspace();
        const step = new RayInstanceStep();

        // Action
        const solidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(1, workspace.solidResult().getBoundaries().size());
        expectDoubleEq(2, workspace.solidResult().getBoundaries().get(0)!.getT());
        expectEq(half, workspace.solidResult().getBoundaries().get(0)!.getGeometry());
        expectEq(2, workspace.solidResult().getInsideSegments().size());
        expectFalse(workspace.solidResult().getInsideSegments().get(0));
        expectTrue(workspace.solidResult().getInsideSegments().get(1));

        // Action
        const instance = workspace.solidResult().getBoundaries().get(0)!.getInstance(0, step);

        // Assert
        expectTrue(instance);
        expectEq(body, step.getInstance());
    });

    it("DeferredDetailPreservesLeafAndOrientation", () => {
        // 1. Arrange
        const solid = new PlanarHalfSpace(2, 0, 0, -4);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
        const boundary = new RayBoundary();
        const detail = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);

        // Action
        const firstHitStatus = solid.queryFirstHit(ray, new RayCrossingQuery(0, 10), null, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectEq(solid, boundary.getGeometry());
        expectDoubleEq(5, boundary.getT());

        // Action
        boundary.setNormalReversed(true);
        const detailHitStatus = solid.querySurfaceDetail(ray, boundary, detail);

        // Assert
        expectEq(RayFirstHitStatus.Hit, detailHitStatus);
        expectDoubleEq(2, detail.getPoint().x());
        expectDoubleEq(-1, detail.getNormal().x());
    });

    it("ContainmentBoundsAndIndependentCopy", () => {
        // 1. Arrange
        const half = new PlanarHalfSpace(2, 0, 0, -2);
        const bounds = new GeometryBounds();

        // Action
        const firstContainment = half.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        const secondContainment = half.classifyPoint(new Vector3Dd(1, 0, 0), 0);
        const thirdContainment = half.classifyPoint(new Vector3Dd(1.05, 0, 0), 0.1);
        const fourthContainment = half.classifyPoint(new Vector3Dd(1.2, 0, 0), 0.1);
        const fifthContainment = half.classifyPoint(new Vector3Dd(), -1);
        const invalid = new PlanarHalfSpace(0, 0, 0, 1);
        const invalidContainment = invalid.classifyPoint(new Vector3Dd(), 0);
        const tiny = new PlanarHalfSpace(1e-200, 0, 0, 0);
        const tinyContainment = tiny.classifyPoint(new Vector3Dd(), 0);
        const shallow = new PlanarHalfSpace(1e-100, 0, 0, 0);
        const shallowContainment = shallow.classifyPoint(new Vector3Dd(1e-250, 0, 0), 0);
        half.getBounds(bounds);
        const copy = half.copyGeometry();
        const ninthContainment = copy!.classifyPoint(new Vector3Dd(), 0);

        // Assert
        expect(firstContainment).toBe(GeometryContainment.Inside);
        expect(secondContainment).toBe(GeometryContainment.Boundary);
        expect(thirdContainment).toBe(GeometryContainment.Boundary);
        expect(fourthContainment).toBe(GeometryContainment.Outside);
        expect(fifthContainment).toBe(GeometryContainment.InvalidInput);
        expect(invalidContainment).toBe(GeometryContainment.InvalidInput);
        expect(tinyContainment).toBe(GeometryContainment.Indeterminate);
        expect(shallowContainment).toBe(GeometryContainment.Indeterminate);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Unbounded);
        expect(copy).not.toBeNull();
        expect(ninthContainment).toBe(GeometryContainment.Inside);
    });

    it("OrderedCrossingAndEndpointStates", () => {
        // 1. Arrange
        const half = new PlanarHalfSpace(2, 0, 0, -2);
        const leaving = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const crossings = new RayCrossingTestCollector();
        const hit = new RayHit(DETAIL_POINT_NORMAL, false);
        const boundary = new RayBoundary();
        const solid = new RaySolidClassification();
        const entering = Ray.fromAffine(new Vector3Dd(3, 0, 0), new Vector3Dd(-2, 0, 0));
        const opposite = new RayCrossingTestCollector();

        // Action
        const crossingsSupport = half.emitRayCrossings(leaving, new RayCrossingQuery(0, 4), crossings);
        const hitStatus = half.queryFirstHit(leaving, new RayCrossingQuery(2, 2), hit, boundary);
        const leavingSolidStatus = half.classifyRay(leaving, new RayCrossingQuery(2, 4), solid);
        const oppositeSupport = half.emitRayCrossings(entering, new RayCrossingQuery(0, 4), opposite);

        // Assert
        expect(crossingsSupport).toBe(RayCrossingSupport.Supported);
        expect(crossings.roots.size()).toBe(1);
        expect(crossings.roots.get(0)).toBe(2);
        expect(crossings.kinds.get(0)).toBe(RayCrossingKind.Leaving);
        expect(crossings.geometries.get(0)).toBe(half);
        expect(hitStatus).toBe(RayFirstHitStatus.Hit);
        expect(boundary.getGeometry()).toBe(half);
        expect(hit.getPoint().x()).toBe(1);
        expect(hit.getNormal().x()).toBe(1);
        expect(leavingSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getBoundaries().size()).toBe(1);
        expect(solid.getInsideSegments().size()).toBe(2);
        expect(solid.getInsideSegments().get(0)).toBe(true);
        expect(solid.getInsideSegments().get(1)).toBe(false);
        expect(oppositeSupport).toBe(RayCrossingSupport.Supported);
        expect(opposite.roots.size()).toBe(1);
        expect(opposite.roots.get(0)).toBe(1);
        expect(opposite.kinds.get(0)).toBe(RayCrossingKind.Entering);

        // Action
        const enteringSolidStatus = half.classifyRay(entering, new RayCrossingQuery(1, 4), solid);

        // Assert
        expect(enteringSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(2);
        expect(solid.getInsideSegments().get(0)).toBe(false);
        expect(solid.getInsideSegments().get(1)).toBe(true);
    });

    it("ParallelAndClippedIntervalsRemainDistinct", () => {
        // 1. Arrange
        const half = new PlanarHalfSpace(1, 0, 0, 0);
        const solid = new RaySolidClassification();

        // Action
        const firstSolidStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(0, 1, 0)),
            new RayCrossingQuery(0, 4),
            solid,
        );

        // Assert
        expect(firstSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(1);
        expect(solid.getInsideSegments().get(0)).toBe(true);

        // Action
        const secondSolidStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(1, 0, 0), new Vector3Dd(0, 1, 0)),
            new RayCrossingQuery(0, 4),
            solid,
        );

        // Assert
        expect(secondSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(1);
        expect(solid.getInsideSegments().get(0)).toBe(false);

        // Action
        const thirdSolidStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(0, 1, 0)),
            new RayCrossingQuery(0, 4),
            solid,
        );

        // Assert
        expect(thirdSolidStatus).toBe(RaySolidQueryStatus.Indeterminate);
        expect(solid.getInsideSegments().isEmpty()).toBe(true);

        // Action
        const fourthSolidStatus = half.classifyRay(
            Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 2),
            solid,
        );

        // Assert
        expect(fourthSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(1);
        expect(solid.getInsideSegments().get(0)).toBe(true);
        expect(solid.getBoundaries().isEmpty()).toBe(true);
    });
});
