// Port of java/base/src/test/vsdk/toolkit/render/ThickLineTessellatorTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { ThickLineTessellator } from "vsdk/toolkit/render/ThickLineTessellator.js";

/**
Exercises the widening of segments into the triangles of lines of a given
width in pixels.
*/
describe("ThickLineTessellatorTest", () => {
    const EPS = 1.0e-6;

    it("given_horizontalSegment_when_tessellated_then_isARectangleOfTheWidth", () => {
        // 1. Arrange
        const positions = new Float32Array([-0.5, 0.0, 0.25, 0.5, 0.0, 0.25]);
        const colors = new Float32Array([1, 0, 0, 0, 0, 1]);

        // Action
        // A width of 10 pixels in a viewport of 100 x 200 pixels
        const lines = new ThickLineTessellator(Matrix4x4d.identityMatrix(), positions, colors, 10.0, 100, 200);

        // Assert
        const p = lines.getPositions();
        const c = lines.getColors();
        expect(p).toHaveLength(18);
        expect(c).toHaveLength(18);
        let minY = Number.MAX_VALUE;
        let maxY = -Number.MAX_VALUE;
        for (let i = 0; i < 6; i++) {
            minY = Math.min(minY, p[3 * i + 1]!);
            maxY = Math.max(maxY, p[3 * i + 1]!);
            expect(Math.abs(p[3 * i + 2]! - 0.25)).toBeLessThanOrEqual(EPS);
            // Red at the start, blue at the end
            if (p[3 * i]! < 0) {
                expect(c[3 * i]).toBe(1.0);
            } else {
                expect(c[3 * i + 2]).toBe(1.0);
            }
        }
        // 10 pixels are 0.1 units of the 2 units of the height of 200 pixels
        expect(Math.abs(maxY - minY - 0.1)).toBeLessThanOrEqual(EPS);
    });

    it("given_segmentsOutsideOrDegenerate_when_tessellated_then_areSkipped", () => {
        // 1. Arrange
        const positions = new Float32Array([
            2.0, 2.0, 0.0, 3.0, 2.0, 0.0, 0.1, 0.1, 0.0, 0.1, 0.1, 0.0, -2.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        ]);
        const colors = new Float32Array(positions.length);

        // Action
        const lines = new ThickLineTessellator(Matrix4x4d.identityMatrix(), positions, colors, 3.0, 100, 100);

        // Assert
        // Only the third one, clipped at x = -1
        const p = lines.getPositions();
        expect(p).toHaveLength(18);
        for (let i = 0; i < 6; i++) {
            expect(p[3 * i]!).toBeGreaterThanOrEqual(-1.0 - EPS);
            expect(p[3 * i]!).toBeLessThanOrEqual(0.0 + EPS);
        }
    });
});
