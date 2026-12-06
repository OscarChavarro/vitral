// Port of java/base/src/test/vsdk/toolkit/render/BoundingBoxPainterTest.java
import { describe, expect, it } from "vitest";
import { BoundingBoxPainter } from "vsdk/toolkit/render/BoundingBoxPainter.js";
import { SelectionCorners } from "vsdk/toolkit/render/SelectionCorners.js";
import { Gizmo3DDrawList } from "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.js";

const EPS = 1.0e-9;
const BOX = [-1, -2, -3, 3, 2, 1];

function expectNear(actual: number, expected: number): void {
    expect(Math.abs(actual - expected)).toBeLessThan(EPS);
}

/**
Exercises the presentations of a bounding box.
*/
describe("BoundingBoxPainterTest", () => {
    it("given_box_when_edgesPainted_then_areTwelveAxisAlignedEdgesOfItsSides", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        // Action
        BoundingBoxPainter.paintEdges(list, BOX);

        // Assert
        expect(list.getPrimitives()).toHaveLength(1);
        const edges = list.getPrimitives()[0]!;
        expect(edges.getNumberOfVertices()).toBe(12 * 2);
        expect(edges.getLineWidth()).toBe(1.0);
        expect(edges.getColor(0).distance(BoundingBoxPainter.EDGES_COLOR)).toBe(0);
        const sides = [4, 4, 4];
        for (let i = 0; i < 12; i++) {
            const d = edges.getVertex(2 * i + 1).subtract(edges.getVertex(2 * i));
            const axis = Math.floor(i / 4);
            expectNear(d.length(), sides[axis]!);
            expectNear([d.x(), d.y(), d.z()][axis]!, sides[axis]!);
        }
    });

    it("given_box_when_selectionCornersPainted_then_areTheSegmentsOfSelectionCorners", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();
        const segments = SelectionCorners.buildSegments(BOX);

        // Action
        BoundingBoxPainter.paintSelectionCorners(list, BOX);

        // Assert
        const corners = list.getPrimitives()[0]!;
        expect(corners.getNumberOfVertices()).toBe(segments.length);
        expect(corners.getColor(0).distance(SelectionCorners.getDefaultColor())).toBe(0);
        for (let i = 0; i < segments.length; i++) {
            expectNear(corners.getVertex(i).subtract(segments[i]!).length(), 0);
        }
    });

    it("given_missingOrIncompleteBox_when_painted_then_addsNothing", () => {
        // 1. Arrange
        const list = new Gizmo3DDrawList();

        // Action
        BoundingBoxPainter.paintEdges(list, null);
        BoundingBoxPainter.paintEdges(list, [0, 0, 0]);
        BoundingBoxPainter.paintSelectionCorners(list, null);
        BoundingBoxPainter.paintSelectionCorners(list, [0, 0, 0]);

        // Assert
        expect(list.getPrimitives()).toHaveLength(0);
    });
});
