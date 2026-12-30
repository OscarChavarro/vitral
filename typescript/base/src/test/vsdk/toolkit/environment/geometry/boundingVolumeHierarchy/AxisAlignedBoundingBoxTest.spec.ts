// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBoxTest.cpp
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { RaySlabReciprocals } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.js";
import { GeometryBounds } from "vsdk/toolkit/environment/geometry/element/GeometryBounds.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";

const expectVectorEq = (expected: Vector3Dd, actual: Vector3Dd): void => {
    expect([actual.x(), actual.y(), actual.z()]).toEqual([expected.x(), expected.y(), expected.z()]);
};

describe("AxisAlignedBoundingBoxTest", () => {
    it("ForwardSlabTestAgreesWithCachedReciprocals", () => {
        // 1. Arrange
        const box = new AxisAlignedBoundingBox(new Vector3Dd(-1, -1, -1), new Vector3Dd(1, 1, 1));
        const origins = [
            new Vector3Dd(-3, 0, 0),
            new Vector3Dd(3, 0, 0),
            new Vector3Dd(0, 0, 0),
            new Vector3Dd(-3, 2, 0),
            new Vector3Dd(-3, 1, 0),
            new Vector3Dd(0, 0, 5),
        ];
        const directions = [
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(0, 1, 0),
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(1, 0, 0),
            new Vector3Dd(0.1, 0.1, -1),
        ];
        const expected = [true, false, true, false, true, true];

        for (let i = 0; i < 6; i++) {
            const ray = new Ray(origins[i]!, directions[i]!);

            // Action
            const firstIntersectsForward = box.intersectsRayForward(ray);
            const secondIntersectsForward = box.intersectsRayForward(ray, new RaySlabReciprocals(directions[i]!));

            // Assert
            expect(firstIntersectsForward, String(i)).toBe(expected[i]);
            expect(secondIntersectsForward, String(i)).toBe(expected[i]);
        }
    });

    it("BoundedSlabTestStopsAtMaximumParameter", () => {
        // 1. Arrange
        const box = new AxisAlignedBoundingBox(new Vector3Dd(2, -1, -1), new Vector3Dd(4, 1, 1));
        const ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));
        const backwards = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(-1, 0, 0));

        // Action
        const firstIntersectsBefore = box.intersectsRayBefore(ray, 10.0);
        const secondIntersectsBefore = box.intersectsRayBefore(ray, 2.0);
        const thirdIntersectsBefore = box.intersectsRayBefore(ray, 1.5);
        const backwardsIntersectsBefore = box.intersectsRayBefore(backwards, 10.0);
        const intersectsForward = box.intersectsRayForward(backwards);

        // Assert
        expect(firstIntersectsBefore).toBe(true);
        expect(secondIntersectsBefore).toBe(true);
        expect(thirdIntersectsBefore).toBe(false);
        expect(backwardsIntersectsBefore).toBe(false);
        expect(intersectsForward).toBe(false);
    });

    it("CombinationsAndUnboundedState", () => {
        // 1. Arrange
        const a = new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 2));
        const b = new AxisAlignedBoundingBox(new Vector3Dd(1, -1, 1), new Vector3Dd(3, 1, 4));

        // Action
        const u = a.enclosing(b);

        // Assert
        expectVectorEq(new Vector3Dd(0, -1, 0), u.getMin());
        expectVectorEq(new Vector3Dd(3, 2, 4), u.getMax());

        // Action
        const n = a.intersection(b);
        const expandedBox = AxisAlignedBoundingBox.empty().expandedBy(new Vector3Dd(5, 6, 7));

        // Assert
        expectVectorEq(new Vector3Dd(1, 0, 1), n.getMin());
        expectVectorEq(new Vector3Dd(2, 1, 2), n.getMax());
        expectVectorEq(new Vector3Dd(1, 1, 1), a.centroid());
        expect(expandedBox.getMin().x()).toBe(5.0);

        // Action
        const firstExtent = b.extent(0);
        const secondExtent = b.extent(2);
        const firstContainsPoint = a.containsPointWithTolerance(new Vector3Dd(2.05, 1, 1), 0.1);
        const secondContainsPoint = a.containsPointWithTolerance(new Vector3Dd(2.2, 1, 1), 0.1);

        // Assert
        expect(firstExtent).toBe(2.0);
        expect(secondExtent).toBe(3.0);
        expect(AxisAlignedBoundingBox.unbounded().isUnbounded()).toBe(true);
        expect(a.isUnbounded()).toBe(false);
        expect(firstContainsPoint).toBe(true);
        expect(secondContainsPoint).toBe(false);
    });

    it("MeasuresMarginsCornersAndPlaneSides", () => {
        // 1. Arrange
        const c: Vector3Dd[] = new Array<Vector3Dd>(8);

        const touching = new AxisAlignedBoundingBox(new Vector3Dd(3, 1, 4), new Vector3Dd(5, 5, 5));
        const apart = new AxisAlignedBoundingBox(new Vector3Dd(3.5, 0, 0), new Vector3Dd(5, 5, 5));

        // Action
        const b = new AxisAlignedBoundingBox(new Vector3Dd(1, -1, 1), new Vector3Dd(3, 1, 4));

        // Assert
        expect(b.maxExtent()).toBe(3.0);
        expect(new AxisAlignedBoundingBox(new Vector3Dd(0, 0, 0), new Vector3Dd(2, 2, 1)).maxExtent()).toBe(2.0);

        // Action
        // Extents (2, 2, 3) at half: margins 1.25 (the minimum), 1.25 and 1.5
        const grown = b.expandedByRelativeMargin(0.5, 1.25);

        // Assert
        expectVectorEq(new Vector3Dd(-0.25, -2.25, -0.5), grown.getMin());
        expectVectorEq(new Vector3Dd(4.25, 2.25, 5.5), grown.getMax());

        // Action
        b.corners(c);
        const isTouchingDisjointFrom = b.isDisjointFrom(touching);
        const isSecondDisjointFrom = b.isDisjointFrom(apart);
        const isThirdDisjointFrom = apart.isDisjointFrom(b);
        const isFirstBehindPlane = b.isBehindPlane(new Vector3Dd(1, 0, 0), -3.0);
        const isSecondBehindPlane = b.isBehindPlane(new Vector3Dd(1, 0, 0), -2.5);
        const isThirdBehindPlane = b.isBehindPlane(new Vector3Dd(-1, 0, 0), 0.5);

        // Assert
        expectVectorEq(new Vector3Dd(1, -1, 1), c[0]!);
        expectVectorEq(new Vector3Dd(3, -1, 1), c[1]!);
        expectVectorEq(new Vector3Dd(1, 1, 1), c[2]!);
        expectVectorEq(new Vector3Dd(3, 1, 4), c[7]!);
        expect(isTouchingDisjointFrom).toBe(false);
        expect(isSecondDisjointFrom).toBe(true);
        expect(isThirdDisjointFrom).toBe(true);

        // Plane x = 3: the box lies on its back side, touching it
        expect(isFirstBehindPlane).toBe(true);
        expect(isSecondBehindPlane).toBe(false);
        expect(isThirdBehindPlane).toBe(true);
    });

    it("ClipRaySegmentReturnsTheClippedInterval", () => {
        // 1. Arrange
        const box = new AxisAlignedBoundingBox(new Vector3Dd(2, -1, -1), new Vector3Dd(4, 1, 1));
        const ray = new Ray(new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0));

        const tMin = [0.0];
        const tMax = [10.0];

        // A zero direction component tests the origin against that slab
        const above = new Ray(new Vector3Dd(0, 2, 0), new Vector3Dd(1, 0, 0));

        // Action
        const isFirstClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);

        // Assert
        expect(isFirstClipped).toBe(true);
        expect(tMin[0]).toBe(2.0);
        expect(tMax[0]).toBe(4.0);

        // Action
        tMin[0] = 0.0;
        tMax[0] = 1.5;
        const isSecondClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);

        // Inside the box the whole interval survives: not reported as a crossing
        tMin[0] = 2.5;
        tMax[0] = 3.0;
        const isThirdClipped = box.clipRaySegment(ray, tMin, tMax, 0.0);
        tMin[0] = 0.0;
        tMax[0] = 10.0;
        const isAboveClipped = box.clipRaySegment(above, tMin, tMax, 0.0);
        const isFifthClipped = box.clipRaySegment(ray, null, tMax, 0.0);

        // Assert
        expect(isSecondClipped).toBe(false);
        expect(isThirdClipped).toBe(false);
        expect(isAboveClipped).toBe(false);
        expect(isFifthClipped).toBe(false);
    });

    it("TransformedCornersEncloseThePlacedBox", () => {
        // 1. Arrange
        let translation = new Matrix4x4d();
        translation = translation.translation(10, 0, 0);

        // Action
        const placed = AxisAlignedBoundingBox.fromTransformedCorners(
            new Vector3Dd(-1, -1, -1),
            new Vector3Dd(1, 1, 1),
            translation,
        );
        const same = AxisAlignedBoundingBox.fromTransformedCorners(
            new Vector3Dd(-1, -1, -1),
            new Vector3Dd(1, 1, 1),
            null,
        );

        // Assert
        expectVectorEq(new Vector3Dd(-1, -1, -1), same.getMin());
        expect(placed.isUnbounded()).toBe(false);

        // Action
        const containsPoint = placed.containsPointWithTolerance(placed.centroid(), 0.0);
        const extent = placed.extent(0);

        // Assert
        expect(containsPoint).toBe(true);
        expect(extent).toBe(2.0);
        expect(placed.getMin().x()).toBe(9.0);
        expect(placed.getMax().x()).toBe(11.0);
    });

    it("FromGeometryBoundsKeepsOnlyFiniteBounds", () => {
        // 1. Arrange
        const finite = new GeometryBounds();
        const isAccepted = finite.setFinite(new Vector3Dd(-1, -2, -3), new Vector3Dd(4, 5, 6));
        const box = AxisAlignedBoundingBox.fromGeometryBounds(finite);
        const other = new GeometryBounds();
        other.setUnbounded();

        // Action
        const firstBox = AxisAlignedBoundingBox.fromGeometryBounds(other);
        other.setEmpty();
        const secondBox = AxisAlignedBoundingBox.fromGeometryBounds(other);
        other.setIndeterminate();
        const thirdBox = AxisAlignedBoundingBox.fromGeometryBounds(other);

        // Assert
        expect(isAccepted).toBe(true);
        expectVectorEq(new Vector3Dd(-1, -2, -3), box.getMin());
        expectVectorEq(new Vector3Dd(4, 5, 6), box.getMax());
        expect(firstBox.isUnbounded()).toBe(true);
        expect(secondBox.isUnbounded()).toBe(true);
        expect(thirdBox.isUnbounded()).toBe(true);
    });
});
