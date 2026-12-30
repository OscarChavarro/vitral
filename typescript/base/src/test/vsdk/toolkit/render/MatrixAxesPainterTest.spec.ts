// Port of java/base/src/test/vsdk/toolkit/render/MatrixAxesPainterTest.java
import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { MatrixAxesPainter } from "vsdk/toolkit/render/MatrixAxesPainter.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThan(EPS);
}

/**
Exercises the presentation of a transformation matrix.
*/
describe("MatrixAxesPainterTest", () => {
    it("given_scaledAndTranslatedMatrix_when_painted_then_areItsAxesFromItsTranslation", () => {
        // 1. Arrange
        const a = new Matrix4x4d().translation(1, 2, 3).multiply(new Matrix4x4d().scale(2, 3, 4));
        const list = new Gizmo3DDrawList();

        // Action
        MatrixAxesPainter.paint(list, a);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const axes = list.getPrimitives()[0]!;
        expect(axes.getNumberOfVertices()).toBe(3 * 2);
        for (let i = 0; i < 3; i++) {
            expectNear(axes.getVertex(2 * i).x(), 1);
            expectNear(axes.getVertex(2 * i).y(), 2);
            expectNear(axes.getVertex(2 * i).z(), 3);
        }
        expectNear(axes.getVertex(1).x(), 3);
        expectNear(axes.getVertex(3).y(), 5);
        expectNear(axes.getVertex(5).z(), 7);
        expect(axes.getColor(0).distance(MatrixAxesPainter.X_COLOR)).toBe(0);
        expect(axes.getColor(2).distance(MatrixAxesPainter.Y_COLOR)).toBe(0);
        expect(axes.getColor(4).distance(MatrixAxesPainter.Z_COLOR)).toBe(0);
    });
});
