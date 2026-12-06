// Port of java/base/src/test/vsdk/toolkit/render/MeshNormalLinesTest.java
import { describe, expect, it } from "vitest";
import { MeshNormalLines } from "vsdk/toolkit/render/MeshNormalLines.js";

const EPS = 1.0e-5;

/// A triangle on the plane z = 1, clockwise seen from +z
const POSITIONS: Float32Array = new Float32Array([0, 0, 1, 0, 1, 1, 1, 0, 1]);
const NORMALS: Float32Array = new Float32Array([0, 0, 1, 0, 0, 1, 0, 0, 1]);

function expectCloseTo(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the line sets that show the normals of triangle arrays.
*/
describe("MeshNormalLinesTest", () => {
    it("given_triangle_when_vertexNormalLinesBuilt_then_oneLinePerVertex", () => {
        // 1. Arrange
        const size = 10;

        // Action
        const lines = MeshNormalLines.buildVertexNormalLines(POSITIONS, NORMALS, 3, size);

        // Assert
        expect(lines).toHaveLength(3 * 6);
        const epsilon = size * MeshNormalLines.NORMAL_START_EPSILON;
        const length = size * MeshNormalLines.VERTEX_NORMAL_SCALE;
        expectCloseTo(lines[2]!, 1 + epsilon);
        expectCloseTo(lines[5]!, 1 + epsilon + length);
        expectCloseTo(lines[6]!, 0);
        expectCloseTo(lines[7]!, 1);
    });

    it("given_triangleFacingTheOrigin_when_triangleNormalLinesBuilt_then_pointsAwayFromIt", () => {
        // 1. Arrange
        const size = 10;

        // Action
        const lines = MeshNormalLines.buildTriangleNormalLines(POSITIONS, 3, size);

        // Assert
        expect(lines).toHaveLength(6);
        const epsilon = size * MeshNormalLines.NORMAL_START_EPSILON;
        const length = size * MeshNormalLines.TRIANGLE_NORMAL_SCALE;
        expectCloseTo(lines[0]!, 1.0 / 3);
        expectCloseTo(lines[1]!, 1.0 / 3);
        expectCloseTo(lines[2]!, 1 + epsilon);
        expectCloseTo(lines[5]!, 1 + epsilon + length);
    });

    it("given_color_when_uniformColorsBuilt_then_everyVertexHasIt", () => {
        // 1. Arrange
        const vertexCount = 4;

        // Action
        const colors = MeshNormalLines.buildUniformColors(vertexCount, MeshNormalLines.TRIANGLE_NORMAL_COLOR);

        // Assert
        expect(Array.from(colors)).toEqual([0, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1]);
    });
});
