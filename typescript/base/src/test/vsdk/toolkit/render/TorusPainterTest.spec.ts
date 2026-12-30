// Port of java/base/src/test/vsdk/toolkit/render/TorusPainterTest.java
import { describe, expect, it } from "vitest";
import type { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Torus } from "vsdk/toolkit/environment/geometry/volume/Torus.js";
import { TorusPainter } from "vsdk/toolkit/render/TorusPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

function countVertices(list: Gizmo3DDrawList, kind: Gizmo3DDrawList.Kind): number {
    let count = 0;
    for (const p of list.getPrimitives()) {
        if (p.getKind() === kind) {
            count += p.getNumberOfVertices();
        }
    }
    return count;
}

function expectCloseTo(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThanOrEqual(EPS);
}

/**
Exercises the points, wires and vertex normals of a torus.
*/
describe("TorusPainterTest", () => {
    it("given_torus_when_pointsPainted_then_onePointPerGridPoint", () => {
        // 1. Arrange
        const torus = new Torus(2, 0.5);
        const list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintPoints(list, torus, 10, 6);

        // Assert
        expect(countVertices(list, Gizmo3DDrawList.Kind.POINTS)).toBe(60);
        const first = list.getPrimitives()[0]!;
        const p: Vector3Dd = first.getVertex(0);
        expectCloseTo(p.x(), 2.5);
        expectCloseTo(p.z(), 0);
        expect(first.getColor(0).equals(TorusPainter.POINT_COLOR)).toBe(true);
    });

    it("given_torus_when_wiresPainted_then_twoSegmentsPerGridPoint", () => {
        // 1. Arrange
        const torus = new Torus(2, 0.5);
        const list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintWires(list, torus, 10, 6);

        // Assert
        expect(countVertices(list, Gizmo3DDrawList.Kind.LINES)).toBe(10 * 6 * 2 * 2);
    });

    it("given_torus_when_normalsPainted_then_segmentsOfNormalLengthOutwards", () => {
        // 1. Arrange
        const torus = new Torus(2, 0.5);
        const list = new Gizmo3DDrawList();

        // Action
        TorusPainter.paintVertexNormals(list, torus, 10, 6);

        // Assert
        const lines = list.getPrimitives()[0]!;
        expect(lines.getNumberOfVertices()).toBe(10 * 6 * 2);
        const start: Vector3Dd = lines.getVertex(0);
        const end: Vector3Dd = lines.getVertex(1);
        expectCloseTo(end.subtract(start).length(), TorusPainter.NORMAL_LENGTH);
        expectCloseTo(end.x(), 2.5 + TorusPainter.NORMAL_LENGTH);
    });
});
