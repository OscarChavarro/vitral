// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/volume/QuadricSurfaceTest.cpp
import { describe, it } from "vitest";
import { expectDoubleEq, expectEq, expectFalse, expectNear, expectTrue } from "../../../GTestAssertions.js";
import { Double } from "java/lang/Double.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { GeometryContainment } from "vsdk/toolkit/environment/geometry/element/GeometryContainment.js";
import { QuadricSurface } from "vsdk/toolkit/environment/geometry/volume/QuadricSurface.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { RayBoundary } from "vsdk/toolkit/environment/geometry/element/RayBoundary.js";
import { RayCrossingKind } from "vsdk/toolkit/environment/geometry/element/RayCrossingKind.js";
import { RayCrossingQuery } from "vsdk/toolkit/environment/geometry/element/RayCrossingQuery.js";
import { RayCrossingSupport } from "vsdk/toolkit/environment/geometry/element/RayCrossingSupport.js";
import { RayCrossingTestCollector } from "../element/RayCrossingTestCollector.js";
import { RayFirstHitStatus } from "vsdk/toolkit/environment/geometry/element/RayFirstHitStatus.js";
import { RayHit } from "vsdk/toolkit/environment/geometry/element/RayHit.js";
import { RaySolidClassification } from "vsdk/toolkit/environment/geometry/element/RaySolidClassification.js";
import { RaySolidQueryStatus } from "vsdk/toolkit/environment/geometry/element/RaySolidQueryStatus.js";
import { SimpleBody } from "vsdk/toolkit/environment/scene/SimpleBody.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

describe("QuadricSurfaceTest", () => {
    it("EllipsoidAndParaboloidUseAffineRoots", () => {
        // 1. Arrange
        const ellipsoid = new QuadricSurface(new Vector3Dd(1, 4, 9), new Vector3Dd(), new Vector3Dd(), -1);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(2, 0, 0));
        const hit = new RayHit(RayHit.DETAIL_POINT | RayHit.DETAIL_NORMAL, false);
        const boundary = new RayBoundary();
        const deferred = new RayHit(RayHit.DETAIL_NORMAL, false);
        const events = new RayCrossingTestCollector();
        const vertical = Ray.fromAffine(new Vector3Dd(1, 0, 3), new Vector3Dd(0, 0, -2));
        const verticalEvents = new RayCrossingTestCollector();
        const plane = new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(0, 0, 1), 0);

        // Action
        const firstHitStatus = ellipsoid.queryFirstHit(ray, new RayCrossingQuery(0, 10), hit, boundary);

        // Assert
        expectEq(RayFirstHitStatus.Hit, firstHitStatus);
        expectDoubleEq(1, boundary.getT());
        expectEq(ellipsoid, boundary.getGeometry());
        expectDoubleEq(-1, hit.getPoint().x());
        expectDoubleEq(-1, hit.getNormal().x());

        // Action
        boundary.setNormalReversed(true);
        const deferredHitStatus = ellipsoid.querySurfaceDetail(ray, boundary, deferred);
        const ellipsoidSupport = ellipsoid.emitRayCrossings(ray, new RayCrossingQuery(0, 10), events);
        const containment = ellipsoid.classifyPoint(new Vector3Dd(), 0);
        const paraboloid = new QuadricSurface(new Vector3Dd(1, 1, 0), new Vector3Dd(), new Vector3Dd(0, 0, -1), 0);
        const paraboloidHitStatus = paraboloid.queryFirstHit(vertical, new RayCrossingQuery(0, 10), hit, boundary);
        const paraboloidSupport = paraboloid.emitRayCrossings(vertical, new RayCrossingQuery(0, 10), verticalEvents);

        // Assert
        expectEq(RayFirstHitStatus.Hit, deferredHitStatus);
        expectDoubleEq(1, deferred.getNormal().x());
        expectEq(RayCrossingSupport.Supported, ellipsoidSupport);
        expectEq(2, events.roots.size());
        expectDoubleEq(1, events.roots.get(0));
        expectDoubleEq(2, events.roots.get(1));
        expectEq(GeometryContainment.Inside, containment);
        expectEq(RayFirstHitStatus.Hit, paraboloidHitStatus);
        expectDoubleEq(1, boundary.getT());
        expectEq(RayCrossingSupport.Supported, paraboloidSupport);
        expectEq(1, verticalEvents.roots.size());
        expectEq(RayCrossingKind.Leaving, verticalEvents.kinds.get(0));

        // Action
        const planeHitStatus = plane.queryFirstHit(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            hit,
            boundary,
        );

        // Assert
        expectEq(RayFirstHitStatus.Indeterminate, planeHitStatus);
    });

    it("SolidIntervalsHandleEllipsoidsComplementsAndClipping", () => {
        // 1. Arrange
        const solid = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1);
        const complement = new QuadricSurface(new Vector3Dd(-1, -1, -1), new Vector3Dd(), new Vector3Dd(), 1);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
        const result = new RaySolidClassification();

        // Action
        const firstSolidStatus = solid.classifyRay(ray, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, firstSolidStatus);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0)!.getT());
        expectDoubleEq(4, result.getBoundaries().get(1)!.getT());
        expectEq(solid, result.getBoundaries().get(0)!.getGeometry());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));

        // Action
        const complementSolidStatus = complement.classifyRay(ray, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, complementSolidStatus);
        expectEq(3, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));
        expectFalse(result.getInsideSegments().get(1));
        expectTrue(result.getInsideSegments().get(2));

        // Action
        const thirdSolidStatus = solid.classifyRay(ray, new RayCrossingQuery(2.5, 3.5), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, thirdSolidStatus);
        expectEq(0, result.getBoundaries().size());
        expectEq(1, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));

        // Action
        const fourthSolidStatus = solid.classifyRay(ray, new RayCrossingQuery(2, 4), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, fourthSolidStatus);
        expectEq(3, result.getInsideSegments().size());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
    });

    it("SolidIntervalsHandleLinearTangencyAndCoincidence", () => {
        // 1. Arrange
        const paraboloid = new QuadricSurface(new Vector3Dd(1, 1, 0), new Vector3Dd(), new Vector3Dd(0, 0, -1), 0);
        const result = new RaySolidClassification();
        const vertical = Ray.fromAffine(new Vector3Dd(1, 0, 3), new Vector3Dd(0, 0, -2));
        const sphere = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1);
        const inverse = new QuadricSurface(new Vector3Dd(-1, -1, -1), new Vector3Dd(), new Vector3Dd(), 1);
        const tangent = Ray.fromAffine(new Vector3Dd(-3, 1, 0), new Vector3Dd(1, 0, 0));
        const plane = new QuadricSurface(new Vector3Dd(), new Vector3Dd(), new Vector3Dd(0, 0, 1), 0);

        // Action
        const paraboloidSolidStatus = paraboloid.classifyRay(vertical, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, paraboloidSolidStatus);
        expectEq(1, result.getBoundaries().size());
        expectEq(2, result.getInsideSegments().size());
        expectDoubleEq(1, result.getBoundaries().get(0)!.getT());
        expectTrue(result.getInsideSegments().get(0));
        expectFalse(result.getInsideSegments().get(1));

        // Action
        const sphereSolidStatus = sphere.classifyRay(tangent, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, sphereSolidStatus);
        expectEq(0, result.getBoundaries().size());
        expectEq(1, result.getInsideSegments().size());
        expectFalse(result.getInsideSegments().get(0));

        // Action
        const inverseSolidStatus = inverse.classifyRay(tangent, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, inverseSolidStatus);
        expectEq(1, result.getInsideSegments().size());
        expectTrue(result.getInsideSegments().get(0));

        // Action
        const planeSolidStatus = plane.classifyRay(
            Ray.fromAffine(new Vector3Dd(), new Vector3Dd(1, 0, 0)),
            new RayCrossingQuery(0, 10),
            result,
        );

        // Assert
        expectEq(RaySolidQueryStatus.Indeterminate, planeSolidStatus);
        expectEq(0, result.getInsideSegments().size());
        expectEq(0, result.getBoundaries().size());
    });

    it("SolidIntervalsPreserveAffineInstanceProvenance", () => {
        // 1. Arrange
        const body = new SimpleBody();
        const quadric = new QuadricSurface(new Vector3Dd(1, 1, 1), new Vector3Dd(), new Vector3Dd(), -1);
        body.setGeometry(quadric);
        body.setPosition(new Vector3Dd(3, 0, 0));
        body.setScale(new Vector3Dd(2, 1, 1));
        const ray = Ray.fromAffine(new Vector3Dd(-1, 0, 0), new Vector3Dd(2, 0, 0));
        const result = new RaySolidClassification();

        // Action
        const solidStatus = body.classifyRay(ray, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, result.getBoundaries().size());
        expectDoubleEq(1, result.getBoundaries().get(0)!.getT());
        expectDoubleEq(3, result.getBoundaries().get(1)!.getT());
        expectEq(quadric, result.getBoundaries().get(0)!.getGeometry());
        expectEq(1, result.getBoundaries().get(0)!.getInstanceCount());
    });

    it("FiniteBoundsEncloseShiftedMixedEllipsoid", () => {
        // 1. Arrange
        const quadric = new QuadricSurface(new Vector3Dd(2, 2, 4), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 6, -4), -2);
        const bounds = new GeometryBounds();
        const extent = Math.sqrt(6.0);
        const legacy = quadric.getMinMax();
        const body = new SimpleBody();

        // Action
        quadric.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectNear(1 - extent, bounds.getMinimum().x(), 1e-12);
        expectNear(1 + extent, bounds.getMaximum().x(), 1e-12);
        expectNear(-2 - extent, bounds.getMinimum().y(), 1e-12);
        expectNear(-2 + extent, bounds.getMaximum().y(), 1e-12);
        expectNear(-1, bounds.getMinimum().z(), 1e-12);
        expectNear(2, bounds.getMaximum().z(), 1e-12);
        expectDoubleEq(bounds.getMinimum().x(), legacy[0]);
        expectDoubleEq(bounds.getMaximum().z(), legacy[5]);

        // Action
        body.setGeometryReference(quadric);
        body.setPosition(new Vector3Dd(4, 0, 0));
        body.setScale(new Vector3Dd(-2, 1, 1));
        body.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectNear(2 - 2 * extent, bounds.getMinimum().x(), 1e-11);
        expectNear(2 + 2 * extent, bounds.getMaximum().x(), 1e-11);
    });

    it("BoundsAreConservativeForUnboundedAndInvalidInputs", () => {
        // 1. Arrange
        const bounds = new GeometryBounds();
        const inverse = new QuadricSurface(new Vector3Dd(-1, -1, -1), new Vector3Dd(), new Vector3Dd(), 1);
        const cylinder = new QuadricSurface(new Vector3Dd(1, 1, 0), new Vector3Dd(), new Vector3Dd(), -1);
        const tiny = new QuadricSurface(new Vector3Dd(1e-15, 1, 1), new Vector3Dd(), new Vector3Dd(), -1);
        const invalid = new QuadricSurface(
            new Vector3Dd(Double.POSITIVE_INFINITY, 1, 1),
            new Vector3Dd(),
            new Vector3Dd(),
            -1,
        );
        const overflow = new QuadricSurface(new Vector3Dd(1e200, 1e200, 1e200), new Vector3Dd(), new Vector3Dd(), -1);

        // Action
        inverse.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        cylinder.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        tiny.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unbounded, bounds.getKind());

        // Action
        invalid.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, bounds.getKind());

        // Action
        overflow.getBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, bounds.getKind());
    });

    it("MixedTermSolidIntervalsAgreeWithAnalyticRoots", () => {
        // 1. Arrange
        const quadric = new QuadricSurface(new Vector3Dd(2, 2, 4), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 6, -4), -2);
        const ray = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
        let result = new RaySolidClassification();

        // Action
        const solidStatus = quadric.classifyRay(ray, new RayCrossingQuery(0, 10), result);

        // Assert
        expectEq(RaySolidQueryStatus.Supported, solidStatus);
        expectEq(2, result.getBoundaries().size());
        expectEq(3, result.getInsideSegments().size());
        expectDoubleEq(2, result.getBoundaries().get(0)!.getT());
        expectDoubleEq(4, result.getBoundaries().get(1)!.getT());
        expectFalse(result.getInsideSegments().get(0));
        expectTrue(result.getInsideSegments().get(1));
        expectFalse(result.getInsideSegments().get(2));
    });
});
