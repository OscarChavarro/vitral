// Port of java/base/src/test/vsdk/toolkit/render/HomogeneousClipperTest.java
import { describe, expect, it } from "vitest";
import { Vector4Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.js";
import { HomogeneousClipper } from "vsdk/toolkit/render/HomogeneousClipper.js";

/**
Exercises the clipping of points, segments and polygons against the
canonical view volume, in homogeneous coordinates.
*/
describe("HomogeneousClipperTest", () => {
    const EPS = 1.0e-9;

    it("given_points_when_tested_then_onlyThoseInsideTheVolumeAreContained", () => {
        // 1. Arrange
        const inside = new Vector4Dd(0.5, -0.5, 0.2, 1.0);
        const border = new Vector4Dd(2.0, 2.0, -2.0, 2.0);
        const outside = new Vector4Dd(1.5, 0.0, 0.0, 1.0);
        const behind = new Vector4Dd(0.0, 0.0, 0.5, -1.0);

        // Action / Assert
        expect(HomogeneousClipper.contains(inside)).toBe(true);
        expect(HomogeneousClipper.contains(border)).toBe(true);
        expect(HomogeneousClipper.contains(outside)).toBe(false);
        expect(HomogeneousClipper.contains(behind)).toBe(false);
    });

    it("given_segmentInside_when_clipped_then_isKept", () => {
        // 1. Arrange
        const a = new Vector4Dd(-0.5, 0.0, 0.0, 1.0);
        const b = new Vector4Dd(0.5, 0.5, 0.5, 1.0);

        // Action
        const clipped = HomogeneousClipper.clipSegment(a, b);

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
        const clipped = HomogeneousClipper.clipSegment(a, b);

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
        expect(HomogeneousClipper.clipSegment(a, b)).toBeNull();
        expect(HomogeneousClipper.clipSegment(c, d)).toBeNull();
    });

    it("given_segmentFromBehindTheViewer_when_clipped_then_keepsTheVisiblePart", () => {
        // 1. Arrange
        // From a point behind the viewer (w < 0) to one inside the volume
        const behind = new Vector4Dd(0.0, 0.0, -3.0, -1.0);
        const inside = new Vector4Dd(0.0, 0.0, 0.5, 1.0);

        // Action
        const clipped = HomogeneousClipper.clipSegment(behind, inside);

        // Assert
        expect(clipped).not.toBeNull();
        expect(HomogeneousClipper.contains(clipped![0]!)).toBe(true);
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
        const clipped = HomogeneousClipper.clipPolygon(triangle);

        // Assert
        // The triangle minus the parts beyond x = 1 and y = 1: a quad
        // (0,0) (1,0) (1,1) (0,1)
        expect(clipped).toHaveLength(4);
        for (const v of clipped) {
            expect(HomogeneousClipper.contains(v)).toBe(true);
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
        const clipped = HomogeneousClipper.clipPolygon(triangle);

        // Assert
        expect(clipped).toHaveLength(0);
    });
});
