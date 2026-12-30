// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/BoxTest.cpp
import { describe, expect, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNe, expectTrue } from "../../../GTestAssertions.js";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { GeometryQueryWorkspace } from "vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.js";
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

describe("BoxTest", () => {
    it("InstancePreservesAffineParameterAndProvenance", () => {
        // 1. Arrange
        const box = new Box(2, 2, 2);
        const body = new SimpleBody();
        body.setGeometryReference(box);
        body.setPosition(new Vector3Dd(10, 0, 0));
        body.setScale(new Vector3Dd(-2, 3, 1));
        const ray = Ray.fromAffine(new Vector3Dd(4, 0, 0), new Vector3Dd(2, 0, 0));
        const workspace = new GeometryQueryWorkspace();
        const step = new RayInstanceStep();

        // Action
        const solidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 5), workspace.solidResult());

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, workspace.solidResult().getBoundaries().size());
        expectDoubleEq(2, workspace.solidResult().getBoundaries().get(0)!.getT());
        expectDoubleEq(4, workspace.solidResult().getBoundaries().get(1)!.getT());
        expectEq(box, workspace.solidResult().getBoundaries().get(0)!.getGeometry());

        // Action
        const instance = workspace.solidResult().getBoundaries().get(0)!.getInstance(0, step);
        const firstContainment = body.classifyPoint(new Vector3Dd(10, 0, 0), 0.1);
        const secondContainment = body.classifyPoint(new Vector3Dd(12.05, 0, 0), 0.1);
        const thirdContainment = body.classifyPoint(new Vector3Dd(10, 2.95, 0), 0.1);
        const fourthContainment = body.classifyPoint(new Vector3Dd(7.8, 0, 0), 0.1);

        // Assert
        expectTrue(instance);
        expectEq(body, step.getInstance());
        // Certified under the reflected nonuniform placement: world x in [8,12],
        // y in [-3,3], z in [-1,1].
        expectEq(GeometryContainment.Inside, firstContainment);
        expectEq(GeometryContainment.Boundary, secondContainment);
        expectEq(GeometryContainment.Boundary, thirdContainment);
        expectEq(GeometryContainment.Outside, fourthContainment);
    });

    it("ArbitraryBoundsSupportSharedSolidQueriesAndDeferredDetail", () => {
        // 1. Arrange
        const box = new Box(new Vector3Dd(-2, -1, -3), new Vector3Dd(4, 3, 1));
        const ray = Ray.fromAffine(new Vector3Dd(-4, 0, 0), new Vector3Dd(1, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const boundary = new RayBoundary();
        const deferred = new RayHit(RayHit.DETAIL_NORMAL, false);
        let result = new RaySolidClassification();
        const copied = new GeometryBounds();

        // Action
        const firstHitStatus = box.queryFirstHit(ray, new RayCrossingQuery(0, 10), hit, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectDoubleEq(2, boundary.getT());
        expectEq(box, boundary.getGeometry());
        expectDoubleEq(-2, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());

        // Action
        boundary.setNormalReversed(true);
        const deferredHitStatus = box.querySurfaceDetail(ray, boundary, deferred);
        const solidStatus = box.classifyRay(ray, new RayCrossingQuery(0, 10), result);
        const containment = box.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        const isHit = box.doIntersectionFirstHit(ray, hit);
        const clone = box.copyGeometry();
        clone!.getBounds(copied);
        box.getRawBounds()[0] = new Vector3Dd(-1, -1, -3);
        const thirdHitStatus = box.queryFirstHit(ray, new RayCrossingQuery(0, 10), null, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, deferredHitStatus);
        expectDoubleEq(1, deferred.getNormal().x());
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0)!.getT());
        expectDoubleEq(8, result.getBoundaries().get(1)!.getT());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
        expectEq(GeometryContainment.Inside, containment);
        expectTrue(isHit);
        expectDoubleEq(-2, hit.getPoint().x());
        expectNe(null, clone);
        expectEq(GeometryBounds.Kind.Finite, copied.getKind());
        expectDoubleEq(-2, copied.getMinimum().x());
        expectDoubleEq(4, copied.getMaximum().x());
        expectEq(RayFirstHitStatus.Hit, thirdHitStatus);
        expectDoubleEq(3, boundary.getT());
    });

    it("FirstHitCrossingsAndClippedSolidShareAffineParameters", () => {
        // 1. Arrange
        const box = new Box(2, 2, 2);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const hits = new RayCrossingTestCollector();
        const hit = new RayHit(DETAIL_POINT_NORMAL, false);
        const boundary = new RayBoundary();
        const solid = new RaySolidClassification();

        // Action
        const support = box.emitRayCrossings(ray, new RayCrossingQuery(0, 4), hits);
        const boundaryHitStatus = box.queryFirstHit(ray, new RayCrossingQuery(0, 4), hit, boundary);

        // Assert
        expect(support).toBe(RayCrossingSupport.Supported);
        expect(hits.roots.size()).toBe(2);
        expect(hits.roots.get(0)).toBe(1);
        expect(hits.roots.get(1)).toBe(2);
        expect(hits.kinds.get(0)).toBe(RayCrossingKind.Entering);
        expect(hits.kinds.get(1)).toBe(RayCrossingKind.Leaving);
        expect(boundaryHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(hit.getHitDistance()).toBe(1);
        expect(hit.getPoint().x()).toBe(-1);
        expect(hit.getNormal().x()).toBe(-1);
        expect(boundary.getGeometry()).toBe(box);
        expect(hit.isDetailAvailabilityKnown()).toBe(true);
        expect(hit.getAvailableDetailMask()).toBe(DETAIL_POINT_NORMAL);

        // Action
        const secondHitStatus = box.queryFirstHit(ray, new RayCrossingQuery(1.1, 1.9), hit);
        const firstSolidStatus = box.classifyRay(ray, new RayCrossingQuery(1.1, 1.9), solid);

        // Assert
        expect(secondHitStatus).toBe(RayFirstHitStatus.Miss);
        expect(firstSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(1);
        expect(solid.getInsideSegments().get(0)).toBe(true);
        expect(solid.getBoundaries().isEmpty()).toBe(true);

        // Action
        const secondSolidStatus = box.classifyRay(ray, new RayCrossingQuery(1, 2), solid);

        // Assert
        expect(secondSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getBoundaries().size()).toBe(2);
        expect(solid.getInsideSegments().size()).toBe(3);
        expect(solid.getInsideSegments().get(0)).toBe(false);
        expect(solid.getInsideSegments().get(1)).toBe(true);
        expect(solid.getInsideSegments().get(2)).toBe(false);
    });

    it("TangencyOverlapAndNumericalFailuresAreExplicit", () => {
        // 1. Arrange
        const box = new Box(2, 2, 2);
        const tangent = new RayCrossingTestCollector();
        const corner = Ray.fromAffine(new Vector3Dd(-2, 0, 0), new Vector3Dd(1, 1, 0));
        const solid = new RaySolidClassification();
        const alongFace = Ray.fromAffine(new Vector3Dd(-2, 1, 0), new Vector3Dd(1, 0, 0));
        const overlap = new RayCrossingTestCollector();
        const parallelMiss = new RayCrossingTestCollector();

        // Action
        const tangentSupport = box.emitRayCrossings(corner, new RayCrossingQuery(0, 4), tangent);
        const cornerSolidStatus = box.classifyRay(corner, new RayCrossingQuery(0, 4), solid);
        const overlapSupport = box.emitRayCrossings(alongFace, new RayCrossingQuery(0, 4), overlap);

        // Assert
        expect(tangentSupport).toBe(RayCrossingSupport.Supported);
        expect(tangent.roots.size()).toBe(1);
        expect(tangent.roots.get(0)).toBe(1);
        expect(tangent.kinds.get(0)).toBe(RayCrossingKind.Tangent);
        expect(cornerSolidStatus).toBe(RaySolidQueryStatus.Supported);
        expect(solid.getInsideSegments().size()).toBe(1);
        expect(solid.getInsideSegments().get(0)).toBe(false);
        expect(overlapSupport).toBe(RayCrossingSupport.Indeterminate);

        // Action
        const alongFaceSolidStatus = box.classifyRay(alongFace, new RayCrossingQuery(0, 4), solid);
        const firstHitStatus = box.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd()),
            new RayCrossingQuery(0, 4),
            null,
        );
        const secondHitStatus = box.queryFirstHit(corner, new RayCrossingQuery(0, 4, 0.001), null);
        const thirdHitStatus = box.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(-1e300, 0, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, Double.POSITIVE_INFINITY),
            null,
        );
        const parallelMissSupport = box.emitRayCrossings(
            Ray.fromAffine(new Vector3Dd(0, 2, 0), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 4),
            parallelMiss,
        );
        const invalid = new Box(2, -2, 2);
        const invalidHitStatus = invalid.queryFirstHit(corner, new RayCrossingQuery(0, 4), null);

        // Assert
        expect(alongFaceSolidStatus).toBe(RaySolidQueryStatus.Indeterminate);
        expect(solid.getInsideSegments().isEmpty()).toBe(true);
        expect(firstHitStatus).toBe(RayFirstHitStatus.InvalidInput);
        expect(secondHitStatus).toBe(RayFirstHitStatus.Unsupported);
        expect(thirdHitStatus).toBe(RayFirstHitStatus.Indeterminate);
        expect(parallelMissSupport).toBe(RayCrossingSupport.Supported);
        expect(parallelMiss.roots.isEmpty()).toBe(true);
        expect(invalidHitStatus).toBe(RayFirstHitStatus.InvalidInput);
    });

    it("EuclideanContainmentBoundsAndIndependentCopy", () => {
        // 1. Arrange
        const box = new Box(2, 4, 6);

        // Action
        const firstContainment = box.classifyPoint(new Vector3Dd(0, 0, 0), 0);
        const secondContainment = box.classifyPoint(new Vector3Dd(1, 0, 0), 0);
        const thirdContainment = box.classifyPoint(new Vector3Dd(1.05, 2.05, 0), 0.1);
        const fourthContainment = box.classifyPoint(new Vector3Dd(1.08, 2.08, 0), 0.1);
        const fifthContainment = box.classifyPoint(new Vector3Dd(), -1);
        const bounds = new GeometryBounds();
        box.getBounds(bounds);
        const copy = box.copyGeometry();

        // Assert
        expect(firstContainment).toBe(GeometryContainment.Inside);
        expect(secondContainment).toBe(GeometryContainment.Boundary);
        expect(thirdContainment).toBe(GeometryContainment.Boundary);
        expect(fourthContainment).toBe(GeometryContainment.Outside);
        expect(fifthContainment).toBe(GeometryContainment.InvalidInput);
        expect(bounds.getKind()).toBe(GeometryBounds.Kind.Finite);
        expect(bounds.getMinimum().x()).toBe(-1);
        expect(bounds.getMaximum().z()).toBe(3);
        expect(copy).not.toBeNull();

        // Action
        box.setSize(4, 4, 4);
        const sixthContainment = copy!.classifyPoint(new Vector3Dd(1.5, 0, 0), 0);

        // Assert
        expect(sixthContainment).toBe(GeometryContainment.Outside);
    });

    it("ArbitraryBoundsAndParallelPolicy", () => {
        // 1. Arrange
        const minimum = new Vector3Dd(-2, -1, -3),
            maximum = new Vector3Dd(4, 3, 1);
        const entry = [Double.NEGATIVE_INFINITY],
            exit = [Double.POSITIVE_INFINITY];
        const overlap = [false];

        // Action
        const firstHitStatus = Box.intersectBounds(
            new Vector3Dd(-4, 0, 0),
            new Vector3Dd(1, 0, 0),
            minimum,
            maximum,
            0,
            true,
            entry,
            exit,
            overlap,
        );

        // Assert
        expect(firstHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(entry[0]).toBe(2);
        expect(exit[0]).toBe(8);
        expect(overlap[0]).toBe(false);

        // Action
        entry[0] = 0;
        exit[0] = Double.POSITIVE_INFINITY;
        const secondHitStatus = Box.intersectBounds(
            new Vector3Dd(5, 0, 0),
            new Vector3Dd(-1e-8, 1, 0),
            minimum,
            maximum,
            1e-7,
            false,
            entry,
            exit,
            overlap,
        );
        entry[0] = Double.NEGATIVE_INFINITY;
        exit[0] = Double.POSITIVE_INFINITY;
        const thirdHitStatus = Box.intersectBounds(
            new Vector3Dd(-4, 3, 0),
            new Vector3Dd(1, 0, 0),
            minimum,
            maximum,
            0,
            true,
            entry,
            exit,
            overlap,
        );

        // Assert
        expect(secondHitStatus).toBe(RayFirstHitStatus.Miss);
        expect(thirdHitStatus).toBe(RayFirstHitStatus.Hit);
        expect(overlap[0]).toBe(true);
    });

    it("given a ray that starts on a face when it enters then it hits the opposite face", () => {
        // 1. Arrange
        const box = new Box(2, 2, 2);

        for (const axis of [0, 1, 2]) {
            for (const side of [-1, 1]) {
                for (const rounding of [-5e-7, -1e-12, 0, 1e-12, 5e-7]) {
                    const inside = new Vector3Dd(
                        axis === 0 ? -side : 0,
                        axis === 1 ? -side : 0,
                        axis === 2 ? -side : 0,
                    );
                    const ray = new Ray(inside.multiply(-1 + rounding), inside);
                    const hit = new RayHit();

                    // Action
                    const found = box.doIntersectionFirstHit(ray, hit);

                    // Assert
                    expect(found).toBe(true);
                    expect(Math.abs(hit.getRay()!.getT() - 2)).toBeLessThan(1e-6);
                    expect(hit.getNormal().subtract(inside).length()).toBeLessThan(1e-12);
                }
            }
        }
    });
});
