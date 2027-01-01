// Port of java/base/src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipperTest.java
import { describe, expect, it } from "vitest";
import { Vector4Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.js";
import { HomogeneousPolygonClipper } from "vsdk/toolkit/environment/geometry/geometricProcessing/polygonClippers/homogeneousPolygonClipper/HomogeneousPolygonClipper.js";

/**
Exercises the clipping of points, segments and polygons against the
canonical view volume, in homogeneous coordinates.
*/
describe("HomogeneousPolygonClipperTest", () => {
    const EPS = 1.0e-9;

    it("given_points_when_tested_then_onlyThoseInsideTheVolumeAreContained", () => {
        // 1. Arrange
        const inside = new Vector4Dd(0.5, -0.5, 0.2, 1.0);
        const border = new Vector4Dd(2.0, 2.0, -2.0, 2.0);
        const outside = new Vector4Dd(1.5, 0.0, 0.0, 1.0);
        const behind = new Vector4Dd(0.0, 0.0, 0.5, -1.0);

        // Action / Assert
        expect(HomogeneousPolygonClipper.contains(inside)).toBe(true);
        expect(HomogeneousPolygonClipper.contains(border)).toBe(true);
        expect(HomogeneousPolygonClipper.contains(outside)).toBe(false);
        expect(HomogeneousPolygonClipper.contains(behind)).toBe(false);
    });

    it("given_segmentInside_when_clipped_then_isKept", () => {
        // 1. Arrange
        const a = new Vector4Dd(-0.5, 0.0, 0.0, 1.0);
        const b = new Vector4Dd(0.5, 0.5, 0.5, 1.0);

        // Action
        const clipped = HomogeneousPolygonClipper.clipSegment(a, b);

        // Assert
        expect(clipped).not.toBeNull();
        expect(clipped![0]!.epsilonEquals(a, EPS)).toBe(true);
        expect(clipped![1]!.epsilonEquals(b, EPS)).toBe(true);
    });

    it("given_segmentCrossingTwoSides_when_clipped_then_endsAreOnTheBorders", () => {
        // 1. Arrange
        const a = new Vector4Dd(-3.0, 0.0, 0.0, 1.0);
        const b = new Vector4Dd(3.0, 0.0, 0.0, 1.0);

        // Action
        const clipped = HomogeneousPolygonClipper.clipSegment(a, b);

        // Assert
        expect(clipped).not.toBeNull();
        expect(Math.abs(clipped![0]!.dividedByW().x() - -1.0)).toBeLessThanOrEqual(EPS);
        expect(Math.abs(clipped![1]!.dividedByW().x() - 1.0)).toBeLessThanOrEqual(EPS);
    });

    it("given_segmentOutsideOrBehind_when_clipped_then_nothingIsLeft", () => {
        // 1. Arrange
        const a = new Vector4Dd(2.0, 0.0, 0.0, 1.0);
        const b = new Vector4Dd(3.0, 0.5, 0.0, 1.0);
        const c = new Vector4Dd(0.0, 0.0, 0.0, -1.0);
        const d = new Vector4Dd(0.1, 0.0, 0.0, -2.0);

        // Action / Assert
        expect(HomogeneousPolygonClipper.clipSegment(a, b)).toBeNull();
        expect(HomogeneousPolygonClipper.clipSegment(c, d)).toBeNull();
    });

    it("given_segmentFromBehindTheViewer_when_clipped_then_keepsTheVisiblePart", () => {
        // 1. Arrange
        // From a point behind the viewer (w < 0) to one inside the volume
        const behind = new Vector4Dd(0.0, 0.0, -3.0, -1.0);
        const inside = new Vector4Dd(0.0, 0.0, 0.5, 1.0);

        // Action
        const clipped = HomogeneousPolygonClipper.clipSegment(behind, inside);

        // Assert
        expect(clipped).not.toBeNull();
        expect(HomogeneousPolygonClipper.contains(clipped![0]!)).toBe(true);
        expect(clipped![0]!.w()).toBeGreaterThan(0.0);
        expect(Math.abs(clipped![0]!.dividedByW().z() - -1.0)).toBeLessThanOrEqual(EPS);
    });

    it("given_triangleOverACorner_when_clipped_then_onlyItsInsidePartIsLeft", () => {
        // 1. Arrange
        const triangle = [
            new Vector4Dd(0.0, 0.0, 0.0, 1.0),
            new Vector4Dd(3.0, 0.0, 0.0, 1.0),
            new Vector4Dd(0.0, 3.0, 0.0, 1.0),
        ];

        // Action
        const clipped = HomogeneousPolygonClipper.clipPolygon(triangle);

        // Assert
        // The triangle minus the parts beyond x = 1 and y = 1: a quad
        // (0,0) (1,0) (1,1) (0,1)
        expect(clipped).toHaveLength(4);
        for (const v of clipped) {
            expect(HomogeneousPolygonClipper.contains(v)).toBe(true);
        }
    });

    it("given_polygonOutside_when_clipped_then_isEmpty", () => {
        // 1. Arrange
        const triangle = [
            new Vector4Dd(2.0, 2.0, 0.0, 1.0),
            new Vector4Dd(3.0, 2.0, 0.0, 1.0),
            new Vector4Dd(2.0, 3.0, 0.0, 1.0),
        ];

        // Action
        const clipped = HomogeneousPolygonClipper.clipPolygon(triangle);

        // Assert
        expect(clipped).toHaveLength(0);
    });
});
